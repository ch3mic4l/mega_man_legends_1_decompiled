"""Snapshot boundaries and routing, using invented code and a fake scheduler only."""
import json
import math
from pathlib import Path
import random
import shutil
import struct
import subprocess
import sys

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / 'tools/mjs'))
import codesnap as cs
import codesnap_audit
import code_entry
import run as runner

REV = 'a' * 40


def elf():
    body = bytearray(52)
    body[:6] = b'\x7fELF\x01\x01'
    struct.pack_into('<HH', body, 16, 1, 8)
    return bytes(body)


def tree(root):
    files = {'asm/us/main/code.s': b'.text\n.word 0\n', 'asm/us/main/.splat-stamp': b'[]\n',
             'asm/us/ovl/st00/.splat-stamp': b'[]\n',
             'expected/split/main/asm/code.s': b'.text\n.word 0\n',
             'expected/split/main/.splat-stamp': b'[]\n',
             'expected/us/main/src/code.c.o': elf(), 'build/us/main.elf': elf(),
             'build/us/main.ld': b'SECTIONS {}\n', 'build/us/main.undefined_funcs_auto.txt': b''}
    for name, body in files.items():
        path = root / name
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_bytes(body)
    return files


@pytest.mark.parametrize('name', ['disks/us/image.chd', 'extract/us/disc/ST00.BIN', 'assets/x.s',
    'build/us/MML.bin', 'build/us/MML.iso', 'build/us/ST00.BIN', 'build/us/ovl/st00.bin',
    'build/us/ram.o.dump', 'captures/image.png', '/asm/us/main/a.s',
    'asm/us/main/../../extract/a.s', 'asm/us/main//a.s', 'asm\\us\\main\\a.s'])
def test_forbidden_paths(name):
    assert not cs.allowed(name)
    with pytest.raises(ValueError, match='forbidden'):
        cs.validate(name, b'invented')


@pytest.mark.parametrize('name', ['asm/us/logo/data/data.data.s',
    'expected/split/logo/asm/data/data.data.s', 'expected/us/logo/code.o',
    'build/us/logo.elf', 'build/us/logo.ld', 'build/us/logo/asm/data.o'])
def test_logo_is_excluded_even_when_it_is_code(name):
    assert not cs.allowed(name)


@pytest.mark.parametrize('suffix', ['o', 'elf'])
def test_embedded_synthetic_tim_is_refused(suffix):
    # Invent a 2x2 direct-colour image; no original game material.
    tim = struct.pack('<III4H4H', 16, 2, 20, 0, 0, 2, 2, 1, 2, 3, 4)
    with pytest.raises(ValueError, match='picture/audio header'):
        cs.validate('build/us/main.' + suffix, elf() + tim)
    cs.validate('build/us/main.' + suffix, elf() + struct.pack('<II', 16, 2))


def test_audit_scans_merged_linked_sections(tmp_path, monkeypatch):
    path = tmp_path / 'build/us/ovl/st00.elf'
    path.parent.mkdir(parents=True)
    path.write_bytes(elf())
    tim = struct.pack('<III4H4H', 16, 2, 20, 0, 0, 2, 2, 1, 2, 3, 4)

    class Section(dict):
        name = '.st00_text'

        def data(self):
            return tim

    class Linked:
        def get_section_by_name(self, name):
            return None

        def iter_sections(self):
            return [Section(sh_type='SHT_PROGBITS', sh_offset=52)]

    monkeypatch.setattr(codesnap_audit, 'ELFFile', lambda stream: Linked())
    row = codesnap_audit.audit(tmp_path)['st00']
    assert row['bytes'] == len(tim)
    assert row['findings'] == [dict(offset=0, size=len(tim), kind='TIM', symbols=[],
        file='build/us/ovl/st00.elf', section='.st00_text', file_offset=52)]


def test_explicit_logo_request_explains_home_route():
    with pytest.raises(ValueError, match='--game-data'):
        runner.main([REV, '--code-only', '--', 'ninja', 'build/us/logo.elf'])


def test_unnamed_logo_function_needs_home(tmp_path):
    folder = tmp_path / 'src/logo'
    folder.mkdir(parents=True)
    (folder / 'code.c').write_text('INCLUDE_ASM("asm/us/logo", func_12345678);')
    assert cs.needs_home('func_12345678', root=tmp_path)
    assert cs.needs_home('invented', 'logo/game', root=tmp_path)
    assert not cs.needs_home('Sce_flag_test', root=tmp_path)


def picture(rng, depth):
    """An invented 4096-byte picture: soft shapes, dithered, with noise; far from a clean ramp."""
    width = {4: 256, 8: 128, 16: 64}[depth]
    levels = []
    for y in range(4096 * 8 // depth // width):
        for x in range(width):
            shade = 6 + 4 * math.sin(x / 19) + 3 * math.cos(y / 7) + rng.choice((-1.5, 0, 1.5)) * ((x ^ y) & 1)
            levels.append(max(0, min(15, int(shade + rng.gauss(0, 1)))))
    if depth == 4:
        return bytes(a | b << 4 for a, b in zip(levels[::2], levels[1::2]))
    if depth == 8:
        return bytes(16 + v * 5 for v in levels)
    return struct.pack('<2048H', *(v * 2 | (v + rng.randrange(2)) << 6 | (31 - v) << 10 for v in levels))


@pytest.mark.parametrize('depth,kind', [(4, 'bytes'), (8, 'bytes'), (16, 'halfwords')])
def test_a_headerless_dithered_picture_is_found(depth, kind):
    data = bytes(4096) + picture(random.Random(1), depth)
    hit, = codesnap_audit.headerless(data)
    assert hit['offset'] == 4096 and kind in hit['kind'].split('+') and 'ADPCM' not in hit['kind']


def test_headerless_adpcm_is_found_at_any_word_phase():
    rng = random.Random(2)
    frames = b''.join(bytes([rng.randrange(5) << 4 | rng.randrange(13), 0]) + rng.randbytes(14) for _ in range(256))
    for phase in (0, 4, 8, 12):
        hit, = codesnap_audit.headerless((bytes(phase) + frames)[:4096])
        assert 'ADPCM' in hit['kind']


def test_code_words_records_and_blank_space_are_not_candidates():
    rng = random.Random(3)
    # Invented load/store/add words (opcode, two registers, small immediate), then {pointer, s16, s16} records.
    code = struct.pack('<1024I', *(rng.choice((0x23, 0x2b, 0x09, 0x0f, 0x05)) << 26 | rng.randrange(1, 32) << 21
                                   | rng.randrange(1, 32) << 16 | rng.randrange(0, 256, 4) for _ in range(1024)))
    records = b''.join(struct.pack('<IHH', 0x80000000 | rng.randrange(1 << 20), rng.randrange(300), rng.randrange(9))
                       for _ in range(512))
    assert codesnap_audit.headerless(code + records + bytes(8192) + b'\xff' * 4096) == []


def invented_code(rng, words):
    """Invented load/store/add words (opcode, two registers, small immediate)."""
    return struct.pack(f'<{words}I', *(rng.choice((0x23, 0x2b, 0x09, 0x0f, 0x05)) << 26 | rng.randrange(1, 32) << 21
                                       | rng.randrange(1, 32) << 16 | rng.randrange(0, 256, 4) for _ in range(words)))


@pytest.mark.parametrize('size,want', [(3000, []), (4096, []), (6144, [(2048, 'half-step')]),
                                       (7096, [(2048, 'half-step'), (3000, 'end')]), (8192, [(2048, 'half-step')]),
                                       (12000, [(2048, 'half-step'), (6144, 'half-step'), (7904, 'end')])])
def test_gap_windows_sit_at_half_steps_and_the_section_end(size, want):
    """m7-toolcarry8 (codeentry1fix2 review P3): where the windows between and after the aligned ones lie."""
    data = bytes(size)
    got = codesnap_audit.gap_windows(data)
    assert [(o, w) for o, _, w in got] == want and all(len(x) == 4096 for _, x, _ in got)


def marked(rng, n):
    """N invented bytes the stub detector below calls a picture (only 0xAA/0xAB, never one repeated byte)."""
    return bytes(rng.choice((0xAA, 0xAB)) for _ in range(n))


def filler(rng, n):
    return bytes(rng.randrange(0xA0) for _ in range(n))


def test_gap_windows_find_straddling_and_tail_data_and_skip_what_is_reported(monkeypatch):
    """The window logic on a stub detector (a window is a picture when every byte is 0xAA/0xAB): data straddling two
    aligned windows or filling the section's last part window is found by a gap window; a gap window overlapping a
    flagged window, or with a half of one repeated byte, is not tested."""
    monkeypatch.setattr(codesnap_audit, 'kinds', lambda w: ['bytes'] if set(w) <= {0xAA, 0xAB} else ['halfwords'] * (len(set(w)) <= 2))
    rng = random.Random(4)
    straddle = filler(rng, 2048) + marked(rng, 4096) + filler(rng, 2048)
    assert [h for _, w in codesnap_audit.windows(straddle) if (h := codesnap_audit.kinds(w))] == []   # the aligned pass misses it
    assert codesnap_audit.headerless(straddle) == [{'offset': 2048, 'size': 4096, 'kind': 'bytes', 'window': 'half-step'}]
    tail = filler(rng, 3000) + marked(rng, 4096)
    assert codesnap_audit.headerless(tail) == [{'offset': 3000, 'size': 4096, 'kind': 'bytes', 'window': 'end'}]
    whole = marked(rng, 6144)                                   # reported by its aligned window: no second, overlapping hit
    assert codesnap_audit.headerless(whole) == [{'offset': 0, 'size': 4096, 'kind': 'bytes'}]
    seam = filler(rng, 2048) + bytes(2048) + b'\xff' * 2048 + filler(rng, 2048)   # padding then fill: two values, not tested
    assert codesnap_audit.headerless(seam) == []


def test_a_picture_straddling_two_aligned_windows_is_found():
    """The real detector: a 4096-byte invented 4-bit picture between invented code, half in each aligned window."""
    rng = random.Random(5)
    data = invented_code(rng, 512) + picture(rng, 4) + invented_code(rng, 512)
    assert [o for o, w in codesnap_audit.windows(data) if codesnap_audit.kinds(w)] == []
    hit, = codesnap_audit.headerless(data)
    assert hit['offset'] == 2048 and hit['window'] == 'half-step' and 'bytes' in hit['kind'].split('+')


def test_the_logo_control_skips_tim_headers_and_palettes():
    pixels = bytes(range(8))
    tim = struct.pack('<IIIHHHH', 16, 8, 12 + 32, 0, 0, 16, 1) + b'\xaa' * 32 + struct.pack('<IHHHH', 20, 0, 0, 2, 2) + pixels
    assert list(codesnap_audit.tim_pixels(bytes(12) + tim + bytes(5))) == [pixels]


@pytest.mark.parametrize('magic', [b'VAGp', b'pBAV', b'pQES'])
def test_synthetic_audio_header_is_refused(magic):
    with pytest.raises(ValueError, match='picture/audio header'):
        cs.validate('build/us/main.o', elf() + magic + bytes(32))


@pytest.mark.parametrize('name,body', [('build/us/disguised.o', b'CHD archive'),
    ('build/us/disguised.elf', b'PS-X EXE'), ('asm/us/main/data.s', b'.incbin "archive.bin"\n'),
    ('build/us/main.ld', b'\x00\xff')])
def test_content_type_is_required(name, body):
    with pytest.raises(ValueError):
        cs.validate(name, body)


def test_publish_is_exact_code_only_and_never_overwrites(tmp_path):
    source = tmp_path / 'source'
    files = tree(source)
    for name in ('build/us/MML.bin', 'build/us/ST00.BIN', 'extract/us/payload', 'assets/image'):
        path = source / name
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_bytes(b'invented forbidden resource')
    result = cs.publish(source, REV, tmp_path / 'snapshots')
    manifest, digest = cs.verify(result, REV)
    assert manifest['files'] == {p: cs.sha256(b) for p, b in files.items()}
    previous = (result / 'manifest.json').stat().st_mtime_ns
    (source / 'asm/us/main/code.s').write_text('changed source')
    assert cs.publish(source, REV, tmp_path / 'snapshots') == result
    assert (result / 'manifest.json').stat().st_mtime_ns == previous
    checkout = tmp_path / 'checkout'
    checkout.mkdir()
    cs.install(result, checkout, REV, digest)
    assert all((checkout / p).read_bytes() == b for p, b in files.items())
    assert not any((checkout / n).exists() for n in ('disks', 'extract', 'assets'))


def test_publisher_reuses_a_read_only_lock_from_another_worker(tmp_path):
    source = tmp_path / 'source'
    tree(source)
    snapshots = tmp_path / 'snapshots'
    snapshots.mkdir()
    lock = snapshots / '.publish.lock'
    lock.write_text('')
    lock.chmod(0o444)
    result = cs.publish(source, REV, snapshots)
    assert cs.verify(result, REV)[0]['rev'] == REV
    assert lock.stat().st_mode & 0o222 == 0


@pytest.mark.parametrize('tampered', [False, True])
def test_concurrent_producer_reuses_only_a_verified_complete_snapshot(tmp_path, monkeypatch, tampered):
    source = tmp_path / 'source'
    tree(source)
    snapshots = tmp_path / 'snapshots'
    snapshots.mkdir()
    rename = Path.rename
    published = []

    def competitor(temporary, destination):
        shutil.copytree(temporary, destination)
        if tampered:
            (destination / 'asm/us/main/code.s').write_text('tampered winner')
        published.append((destination / 'manifest.json').stat().st_mtime_ns)
        return rename(temporary, destination)

    monkeypatch.setattr(Path, 'rename', competitor)
    if tampered:
        with pytest.raises(ValueError, match='hash mismatch'):
            cs.publish(source, REV, snapshots)
    else:
        assert cs.publish(source, REV, snapshots) == snapshots / REV
        assert cs.verify(snapshots / REV, REV)[0]['rev'] == REV
    assert (snapshots / REV / 'manifest.json').stat().st_mtime_ns == published[0]
    assert list(snapshots.iterdir()) == [snapshots / REV]


@pytest.mark.parametrize('changed', ['asm/us/main/code.s', 'manifest.json', 'SHA256SUMS', 'extract/raw'])
def test_tamper_refused_before_install(tmp_path, changed):
    source = tmp_path / 'source'
    tree(source)
    result = cs.publish(source, REV, tmp_path / 'snapshots')
    _, digest = cs.verify(result, REV)
    target = result / changed
    target.parent.mkdir(exist_ok=True)
    target.write_bytes(b'tampered')
    checkout = tmp_path / 'checkout'
    with pytest.raises(ValueError):
        cs.install(result, checkout, REV, digest)
    assert not checkout.exists()


def test_a_format_1_snapshot_is_refused(tmp_path):
    # Format 1 allowed LOGO pictures. Keep everything else valid, hashes included.
    tree(tmp_path / 'source')
    folder = cs.publish(tmp_path / 'source', REV, tmp_path / 'snapshots')
    assert cs.metadata(folder, REV) and cs.verify(folder, REV)
    manifest = json.loads((folder / 'manifest.json').read_text())
    old = json.dumps(dict(manifest, format=1))
    (folder / 'manifest.json').write_text(old)
    (folder / 'SHA256SUMS').write_text(''.join(f'{v}  {k}\n' for k, v in sorted(
        {**manifest['files'], 'manifest.json': cs.sha256(old.encode())}.items())))
    for check in (cs.metadata, cs.verify):
        with pytest.raises(ValueError, match='revision/format mismatch'):
            check(folder, REV)


def test_links_are_refused_in_inputs_and_outputs(tmp_path):
    source = tmp_path / 'source'
    tree(source)
    (source / 'asm/us/main/linked.s').symlink_to(source / 'asm/us/main/code.s')
    with pytest.raises(ValueError, match='non-regular'):
        cs.publish(source, REV, tmp_path / 'snapshots')
    (source / 'asm/us/main/linked.s').unlink()
    result = cs.publish(source, REV, tmp_path / 'snapshots')
    _, digest = cs.verify(result, REV)
    (result / 'asm/us/main/code.s').unlink()
    (result / 'asm/us/main/code.s').symlink_to(source / 'asm/us/main/code.s')
    with pytest.raises(ValueError, match='non-regular'):
        cs.verify(result, REV, digest)


def test_code_only_submission_is_revision_loaded_without_home_entry(tmp_path, monkeypatch):
    monkeypatch.setattr(runner.game_data, "STORE", tmp_path / "cold")
    tree(tmp_path / 'source')
    cs.publish(tmp_path / 'source', REV, tmp_path / 'snapshots')
    monkeypatch.setattr(cs, 'SNAPSHOTS', tmp_path / 'snapshots')
    monkeypatch.setattr(cs, 'verify', lambda *a, **k: pytest.fail('host verified snapshot payload'))
    monkeypatch.setattr(runner, 'SHARE', tmp_path / 'repos')
    monkeypatch.setattr(runner, 'git', lambda *a, **kw: REV)
    monkeypatch.setattr(runner, 'submodules', lambda *a: iter(()))
    monkeypatch.setattr(runner, 'publish', lambda *a: None)
    monkeypatch.setattr(runner.verdicts, 'publish_rev', lambda *a: (None, []))
    monkeypatch.setattr(runner.subprocess, 'check_output', lambda *a, **k: (ROOT / 'requirements.txt').read_bytes())
    calls = []
    monkeypatch.setattr(runner.subprocess, 'run', lambda args, **kw: calls.append(args) or subprocess.CompletedProcess(args, 0))
    options = ['-d', '-c', '2', '-m', '4G', '-t', '30m', '--key', 'invented']
    assert runner.main([REV, '--code-only', *options, '--', 'ninja', 'expected']) == 0
    args, = calls
    assert '--home-only' not in args and '/opt/mml/entry.sh' not in args
    assert '--game-data' in args and '--image' in args and '--portable' not in args
    assert 'code_entry.py' in args[args.index('-c', args.index('--') + 1) + 1]
    assert not any('disks' in word or 'make extract' in word for word in args)
    assert args[-2:] == ['ninja', 'expected']


def test_host_metadata_reads_no_payload_but_install_rejects_corruption(tmp_path, monkeypatch):
    tree(tmp_path / 'source')
    folder = cs.publish(tmp_path / 'source', REV, tmp_path / 'snapshots')
    monkeypatch.setattr(cs, 'SNAPSHOTS', tmp_path / 'snapshots')
    (folder / 'expected/us/main/src/code.c.o').write_bytes(b'corrupt object')
    original = Path.open
    def metadata_only(path, *args, **kwargs):
        assert path.name in ('manifest.json', 'SHA256SUMS'), str(path)
        return original(path, *args, **kwargs)
    with monkeypatch.context() as guarded:
        guarded.setattr(Path, 'open', metadata_only)
        assert cs.available(REV)
        _, digest = cs.metadata(folder, REV)
    with pytest.raises(ValueError, match='hash mismatch'):
        cs.install(folder, tmp_path / 'checkout', REV, digest)


@pytest.mark.parametrize('route', ['revision', 'split', None])
def test_code_only_available_uses_resolver_and_callers_checkout(tmp_path, monkeypatch, route):
    calls = []
    def resolve(rev, root):
        calls.append((rev, root))
        return (tmp_path / 'snapshot', 'b' * 64, route) if route else None
    monkeypatch.setattr(cs, 'resolve', resolve)
    assert cs.code_only_available(REV, tmp_path) is (route is not None)
    assert calls == [(REV, tmp_path)]


def test_code_only_available_does_not_hide_invalid_metadata(monkeypatch):
    def resolve(*args):
        raise ValueError('incomplete snapshot')
    monkeypatch.setattr(cs, 'resolve', resolve)
    with pytest.raises(ValueError, match='incomplete snapshot'):
        cs.code_only_available(REV)


@pytest.mark.parametrize('route', ['--code-only', '--code-portable'])
@pytest.mark.parametrize('published', [True, False])
def test_missing_snapshot_submits_one_configured_job(monkeypatch, capsys, route, published):
    other = 'b' * 40
    monkeypatch.setattr(runner, 'git', lambda *a: other if a[-1].startswith('tip^') else REV)
    monkeypatch.setattr(cs, 'resolve', lambda *_: None)
    monkeypatch.setattr(runner, 'game_options', lambda sha: ['--portable', '--game-data'] if published else None)
    monkeypatch.setattr(runner, 'home_inputs', lambda: ['--portable'])
    monkeypatch.setattr(runner, 'submodules', lambda *a: [])
    pins, calls = [], []
    monkeypatch.setattr(runner, 'publish_all', lambda items, ref: pins.extend(item[2] for item in items))
    monkeypatch.setattr(runner.verdicts, 'publish_rev', lambda *a: (None, []))
    monkeypatch.setattr(runner.subprocess, 'check_output', lambda *a, **kw: (ROOT / 'requirements.txt').read_bytes())
    monkeypatch.setattr(runner.subprocess, 'run', lambda args, **kw: pytest.fail(str(args)))
    monkeypatch.setattr(runner, 'timed_submit', lambda args, detached, cwd: calls.append(args) or (0, 'job-1\n', False))
    monkeypatch.setattr(runner, 'record_submission', lambda *a: None)
    opts = ['-d', '-c', '2', '-m', '4G', '-t', '30m', '--key', 'invented', '--rerun-failed']
    refs = ['--code-ref', 'tip'] if route == '--code-portable' else []
    cmd = ['bash', '-ec', 'ninja | cat', 'arg with spaces']
    assert runner.main([REV, route, *refs, *opts, '--', *cmd]) == 0
    args, = calls
    assert args[:2] == ['mjs', 'run'] and args[args.index('--key') + 1] == 'invented-plain'   # m7-snapchain2
    assert '--rerun-failed' in args and '-d' in args and '--portable' in args
    assert ('--game-data' in args) == published and ('--home-only' in args) != published
    entry = args[args.index('--') + 1:]
    assert entry[:4] == ['./game/entry.sh', REV, 'bash', '-ec']
    assert 'configure.py --version us' in entry[4] and entry[4].endswith('exec "$@"')
    lines = entry[4].splitlines()   # m7-snapchain3: expected/ is built after configure, before the command
    assert lines.index('.venv/bin/python configure.py --version us') < lines.index('ninja -j"${MJS_CPUS:-4}" expected') \
        < lines.index('exec "$@"')
    assert pins == ([REV, other] if refs else [REV])
    assert ('git fetch origin ' + other in entry[4]) == bool(refs)
    assert entry[-4:] == ['bash', '-ec', 'set -o pipefail\nninja | cat', 'arg with spaces']
    out, err = capsys.readouterr()
    assert out.splitlines()[-1] == 'job-1' and 'MJS has no job dependency' in err and 'under key invented-plain' in err


# m7-snapchain2: the plain fallback never shares the snapshot route's MJS key. FakeKeys plays MJS's keyed submit: a known key
# with another command is refused (KeyConflict, MJS mjs/db.py), a known key with the same command returns its job.
SNAP = (Path('/invented/snap'), 'd' * 64, 'revision')


class FakeKeys:
    def __init__(self):
        self.by_key, self.calls = {}, []

    def __call__(self, args, detached, cwd=None):
        sep = args.index('--')
        key, = [v.partition('=')[2] or args[i + 1] for i, v in enumerate(args[:sep]) if v.partition('=')[0] == '--key']
        entry = tuple(args[sep + 1:])
        self.calls.append((key, entry))
        if key in self.by_key and self.by_key[key][1] != entry:
            return 2, f'KeyConflict: key {key} names another command\n', False
        self.by_key.setdefault(key, (f'job-{len(self.by_key) + 1}', entry))
        return 0, self.by_key[key][0] + '\n', False


def fake_route(monkeypatch, snap):
    """runner with every publish stubbed; SNAP is a one-item list (None: no snapshot) the test may change between submits."""
    monkeypatch.setattr(runner, 'git', lambda *a: REV if a[0] == 'rev-parse' else '')
    monkeypatch.setattr(cs, 'resolve', lambda *_: snap[0])
    monkeypatch.setattr(runner, 'game_options', lambda sha: ['--portable', '--game-data'])
    monkeypatch.setattr(runner, 'game_paths', lambda sha: ('disc', 'extract', 'tools', 'expected'))
    monkeypatch.setattr(runner, 'tools_env', lambda: [])
    monkeypatch.setattr(runner.code_entry, 'bootstrap', lambda sha, folder, digest, cmd: ['snapshot-entry', sha, *cmd])
    monkeypatch.setattr(runner, 'submodules', lambda *a: [])
    monkeypatch.setattr(runner, 'publish_all', lambda items, ref: None)
    monkeypatch.setattr(runner.verdicts, 'publish_rev', lambda *a: (None, []))
    monkeypatch.setattr(runner.subprocess, 'check_output', lambda *a, **kw: (ROOT / 'requirements.txt').read_bytes())
    monkeypatch.setattr(runner, 'record_submission', lambda *a: None)
    fake = FakeKeys()
    monkeypatch.setattr(runner, 'timed_submit', fake)
    return fake


OPTS = ['-d', '-c', '2', '-m', '4G', '-t', '30m', '--key', 'mml-x-check']


@pytest.mark.parametrize('order', [('none', 'snap'), ('snap', 'none')])
def test_fallback_and_snapshot_routes_never_share_a_key(monkeypatch, order):
    """Both orders: a fallback, then a snapshot published and a --rerun-failed resubmit (and the reverse) submit two jobs under
    two keys; neither meets a KeyConflict (BASE: the second submit reused the key with another command and was refused)."""
    snap = [None]
    fake = fake_route(monkeypatch, snap)
    for i, which in enumerate(order):
        snap[0] = SNAP if which == 'snap' else None
        assert runner.main([REV, '--code-only', *OPTS, *(['--rerun-failed'] if i else []), '--', 'ninja']) == 0
    keys = [k for k, _e in fake.calls]
    want = {'none': 'mml-x-check-plain', 'snap': 'mml-x-check'}
    assert keys == [want[w] for w in order] and len(fake.by_key) == 2
    assert fake.by_key['mml-x-check'][1][0] == 'snapshot-entry'
    assert fake.by_key['mml-x-check-plain'][1][0] == './game/entry.sh'


# Contract matrix (a): each input that decides the key or the route, changed alone.
def test_identity_revision_alone_keeps_the_key(monkeypatch):
    """Only the revision changes (same caller key, route, command, no snapshot): each revision, against its own MJS key state,
    submits that revision under the unchanged key mml-x-check-plain. Against one shared key state the second revision meets
    MJS's KeyConflict (same key, another command): the route adds no revision to the key, so callers must (snapchain2fix1)."""
    other = 'c' * 40
    for rev in (REV, other):
        fake = fake_route(monkeypatch, [None])   # independent FakeKeys state per revision
        monkeypatch.setattr(runner, 'git', lambda *a, rev=rev: rev)
        assert runner.main([rev, '--code-only', *OPTS, '--', 'ninja']) == 0
        (key, entry), = fake.calls
        assert key == 'mml-x-check-plain' and entry[1] == rev
    fake = fake_route(monkeypatch, [None])       # one shared key state: the expected refusal, stated
    for rev, want in ((REV, 0), (other, 2)):
        monkeypatch.setattr(runner, 'git', lambda *a, rev=rev: rev)
        assert runner.main([rev, '--code-only', *OPTS, '--', 'ninja']) == want
    assert [(k, e[1]) for k, e in fake.calls] == [('mml-x-check-plain', REV), ('mml-x-check-plain', other)]
    assert len(fake.by_key) == 1 and fake.by_key['mml-x-check-plain'][1][1] == REV


def test_identity_snapshot_presence_alone_changes_the_key(monkeypatch):
    snap = [SNAP]
    fake = fake_route(monkeypatch, snap)
    assert runner.main([REV, '--code-only', *OPTS, '--', 'ninja']) == 0
    snap[0] = None
    assert runner.main([REV, '--code-only', *OPTS, '--', 'ninja']) == 0
    assert [k for k, _e in fake.calls] == ['mml-x-check', 'mml-x-check-plain']


def test_identity_route_code_only_or_portable_same_fallback(monkeypatch):
    fake = fake_route(monkeypatch, [None])
    for route in ('--code-only', '--code-portable'):
        assert runner.main([REV, route, *OPTS, '--', 'ninja']) == 0
    (k1, e1), (k2, e2) = fake.calls
    assert k1 == k2 == 'mml-x-check-plain' and e1 == e2 and len(fake.by_key) == 1   # one job, no conflict


@pytest.mark.parametrize('spelling', [['--key', 'K2'], ['--key=K2']])
def test_identity_caller_key_alone_changes_the_plain_key(monkeypatch, spelling):
    fake = fake_route(monkeypatch, [None])
    opts = ['-d', '-c', '2', '-m', '4G', '-t', '30m']
    assert runner.main([REV, '--code-only', *opts, '--key', 'K1', '--', 'ninja']) == 0
    assert runner.main([REV, '--code-only', *opts, *spelling, '--', 'ninja']) == 0
    assert [k for k, _e in fake.calls] == ['K1-plain', 'K2-plain']


def test_with_plain_key_spellings():
    assert runner.with_plain_key(['-d', '--key', 'K', '-c', '1']) == (['-d', '--key', 'K-plain', '-c', '1'], 'K-plain')
    assert runner.with_plain_key(['--key=K']) == (['--key=K-plain'], 'K-plain')
    assert runner.with_plain_key(['--ke', 'K']) == (['--ke', 'K'], None)    # ambiguous (--keep): MJS refuses it, not a key
    assert runner.with_plain_key(['-d']) == (['-d'], None)


def test_plan_key_accepts_the_plain_form():
    import gateplan
    assert gateplan.key_matches('k', 'k') and gateplan.key_matches('k-plain', 'k')
    assert not gateplan.key_matches('other', 'k') and not gateplan.key_matches(None, 'k')
    assert not gateplan.key_matches('k-plain-plain', 'k')


@pytest.mark.parametrize('route', ['--code-only', '--code-portable'])
@pytest.mark.parametrize('state', ['missing', 'present', 'lookup-fails'])
def test_dry_run_predicts_the_real_route(monkeypatch, capsys, route, state):
    """Item 2 + matrix (b): the dry run resolves the snapshot as the submit does; a failed lookup is an MJS GAP, exit 2."""
    fake = fake_route(monkeypatch, [SNAP if state == 'present' else None])
    if state == 'lookup-fails':
        def boom(*_):
            raise ValueError('snapshot metadata incomplete (invented)')
        monkeypatch.setattr(cs, 'resolve', boom)
    rc = runner.main([REV, route, '--dry-run', *OPTS, '--', 'ninja'])
    out, err = capsys.readouterr()
    assert fake.calls == []
    if state == 'lookup-fails':
        assert rc == 2 and out == '' and err.startswith('MJS GAP: code-only snapshot lookup failed')
    elif state == 'missing':
        assert rc == 0 and 'route=plain fallback (no code-only snapshot)' in out and 'key=mml-x-check-plain' in out
        assert 'home-only=no game-data=yes' in out and 'verified revision snapshot' not in out
        assert 'game entry + configure wrapper + expected/ build' in out   # m7-snapchain3
    else:
        assert rc == 0 and 'plain fallback' not in out and 'verified revision snapshot' in out


def test_dry_run_fallback_without_published_inputs_goes_home(monkeypatch, capsys):
    fake_route(monkeypatch, [None])
    monkeypatch.setattr(runner, 'game_paths', lambda sha: None)
    assert runner.main([REV, '--code-only', '--dry-run', *OPTS, '--', 'ninja']) == 0
    out = capsys.readouterr().out
    assert 'home-only=yes' in out and 'game-data=yes' not in out and 'route=plain fallback' in out


# m7-snapchain3 contract matrix (a): each input that decides the route and its steps, changed alone (snapshot present, route,
# whether the command reads expected/); (b) the expected/ build fails closed: the command never runs without it.
EXPECTED_STEP = 'ninja -j"${MJS_CPUS:-4}" expected'


def fallback_script(entry):
    """The wrapper script of a plain-route entry (./game/entry.sh REV bash -ec SCRIPT snapshot-fallback CMD...), else None."""
    return entry[4] if entry[:1] == ('./game/entry.sh',) and entry[2:4] == ('bash', '-ec') else None


@pytest.mark.parametrize('route', ['--code-only', '--code-portable'])
@pytest.mark.parametrize('snapshot', [True, False])
@pytest.mark.parametrize('command', [['ninja'], ['.venv/bin/python', 'tools/progress.py'], ['bash', '-ec', 'tools/x.sh']])
def test_matrix_expected_step_per_route_input(tmp_path, monkeypatch, route, snapshot, command):
    """Snapshot present: the snapshot route (--code-only: the snapshot entry, whose graph builds expected/ objects from the
    snapshot's split; --code-portable: the preparation job of that snapshot; no wrapper either way). Missing: the plain wrapper
    with the expected/ build, for either route spelling and whatever the command (one that reads expected/, one that does not,
    one whose need cannot be told: all build it). The preparation is stubbed at its submit (no /mjs path: farm-safe)."""
    fake = fake_route(monkeypatch, [SNAP if snapshot else None])
    monkeypatch.setenv('MML_CODEPREP_DIR', str(tmp_path / 'codeprep'))
    preps = []
    monkeypatch.setattr(runner, 'prep_submit', lambda sha, refs, cmd, found, *a, **kw: preps.append(found) or 'prep-1')
    finish = runner.code_portable_finish
    monkeypatch.setattr(runner, 'code_portable_finish',
                        lambda pending: finish(pending) if pending.get('plain') else (preps.append(pending['job']) or 0))
    assert runner.main([REV, route, *OPTS, '--', *command]) == 0
    if snapshot and route == '--code-portable':
        assert fake.calls == [] and preps == [SNAP, 'prep-1']
        return
    assert preps == []
    (_key, entry), = fake.calls
    script = fallback_script(entry)
    if snapshot:
        assert entry[0] == 'snapshot-entry' and script is None
    else:
        assert script is not None and EXPECTED_STEP in script.splitlines()
        assert entry[5] == 'snapshot-fallback' and entry[-1].endswith(command[-1])


@pytest.mark.parametrize('build_ok', [True, False])
def test_matrix_expected_build_fails_closed(tmp_path, monkeypatch, build_ok):
    """(b) The real wrapper under bash with a stub configure and ninja: a failed expected/ build ends the job before the
    command (no marker, exit != 0); a good one runs configure, the build, then the command, in that order."""
    fake = fake_route(monkeypatch, [None])
    assert runner.main([REV, '--code-portable', *OPTS, '--', 'sh', '-c', 'echo command >> log']) == 0
    (_key, entry), = fake.calls
    work = tmp_path / 'job'
    (work / '.venv/bin').mkdir(parents=True)
    stubs = tmp_path / 'stubs'
    stubs.mkdir()
    (work / '.venv/bin/python').write_text('#!/bin/sh\necho "configure $*" >> log\n')
    (stubs / 'ninja').write_text('#!/bin/sh\necho "ninja $*" >> log\n' + ('' if build_ok else 'exit 1\n'))
    for path in (work / '.venv/bin/python', stubs / 'ninja'):
        path.chmod(0o755)
    env = {'PATH': f'{stubs}:/usr/bin:/bin', 'MJS_CPUS': '3'}
    result = subprocess.run(list(entry[2:]), cwd=work, env=env, capture_output=True, text=True)
    log = (work / 'log').read_text().splitlines()
    if build_ok:
        assert result.returncode == 0 and log == ['configure configure.py --version us', 'ninja -j3 expected', 'command']
        assert 'mjs-fallback: expected/ built in ' in result.stdout
    else:
        assert result.returncode != 0 and log == ['configure configure.py --version us', 'ninja -j3 expected']


def test_corrupt_snapshot_never_falls_back(tmp_path, monkeypatch):
    monkeypatch.setattr(cs, 'SNAPSHOTS', tmp_path)
    monkeypatch.setattr(runner, 'git', lambda *a, **kw: REV)
    (tmp_path / REV).mkdir()
    with pytest.raises(ValueError, match='incomplete'):
        runner.main([REV, '--code-only', '--', 'ninja'])
    with pytest.raises(ValueError, match='incomplete'):
        runner.main([REV, '--code-portable', '-c', '1', '-m', '2G', '-t', '15m', '--key', 'bad', '--', 'ninja'])
    with pytest.raises(ValueError, match='without --kind or --home-only'):
        runner.main([REV, '--code-only', '--home-only', '--', 'ninja'])


def test_away_paths_cover_command_env_and_named_entry():
    folder = cs.snapshot(REV)
    args = code_entry.bootstrap(REV, folder, 'b' * 64, ['ninja'])
    command = ' '.join(args)
    assert str(folder) in command and '/mjs/repos/mml.git' in command
    assert '--home-only' not in command and '/opt/mml/entry.sh' not in command
    for body in [command, (ROOT / 'tools/mjs/portable_entry.sh').read_text(),
                 (ROOT / 'tools/mjs/portable_gte.sh').read_text()]:
        assert '/mjs ' not in body and '/mjs\n' not in body and '/disks' not in body
        assert '/..' not in body and '/{bin,' not in body
    # The loaded entry creates only verified tool links; no extraction invocation.
    entry = (ROOT / 'tools/mjs/code_entry.py').read_text()
    # m7-dualpath1fix1: no unverified default; the bin it links is the verified resolver's (code_entry.tools_dir)
    assert "Path('/mjs/data/mml/bin')" not in entry
    assert "game_data.resolve(name" in entry
    assert entry.index("tools = tools_dir(os.environ") < entry.index("symlink_to(tools)")
    assert 'make extract' not in entry and "symlink_to('/mjs/data/mml/disks')" not in entry


@pytest.mark.parametrize('contents', [None, '', '[unrelated]\n    value = invented\n'])
def test_code_entry_handles_dependencies_with_no_submodule_paths(tmp_path, contents):
    if contents is not None:
        (tmp_path / '.gitmodules').write_text(contents)
    code_entry.submodules(tmp_path)


def test_code_entry_refuses_invalid_submodule_configuration(tmp_path):
    (tmp_path / '.gitmodules').write_text('[unfinished\n')
    with pytest.raises(subprocess.CalledProcessError):
        code_entry.submodules(tmp_path)
