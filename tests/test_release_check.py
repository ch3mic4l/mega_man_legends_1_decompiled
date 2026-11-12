"""Release manifest/press agreement, false-PASS mutations, isolation, timeout and farm cleanup."""
from argparse import Namespace
import copy
import hashlib
import json
import os
from pathlib import Path
import subprocess
import sys

import pytest
import yaml

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / 'tools/pc'))
import release_check as rc
import release_farm as rf


def entry():
    return dict(id='first', start='new_game', frames=20, presses=['pass:2 START'], evidence='documented route',
                checks=[{'pass': 20, 'facts': {'stage': 0, 'hp': 80}, 'evidence': 'documented end'}])


def manifest(tmp_path, entries=None):
    (tmp_path / 'config').mkdir(exist_ok=True)
    p = tmp_path / 'config/release_milestones.yaml'
    p.write_text(yaml.safe_dump(dict(version=1, milestones=entries or [entry()])))
    return p


def test_real_yaml_and_all_lane6_routes_agree():
    doc, warnings = rc.load()
    assert all(w.startswith('route config/pc_play_') for w in warnings)
    represented = {e['milestone'] for e in doc['milestones']}
    # the story-chain rows of the lane6 routes (m7-pcplay12; the card routes, rows 31 and 33's cards, wait for P21's re-record)
    story = {20, 21, 24, 25, 26, 29, 30, 32, 33}
    assert represented == set(range(1, 17)) | {19} | story
    routes = [e for e in doc['milestones'] if e['id'].startswith('route-')]
    assert len(routes) == 9 and all(e['press_file'] == f"config/pc_play_{e['id'][6:]}.press" for e in routes)
    # every route entry checks its own end pass, not only a shared prefix (m7-pcplay12 review fix)
    assert all(any(c['pass'] == e['frames'] for c in e['checks']) for e in routes)
    # Every lane6 press file has a milestone except the card routes whose cards no New Game route makes on this
    # tree (sub9west's 96794 and attack's 95298 saves, P21); this list only shrinks. Other lanes' files are excluded.
    foreign = {'config/pc_play_death_continue.press'} | {f'config/{q.name}' for q in (ROOT / 'config').glob('pc_play_seg_*.press')}
    p21_pending = {f'config/pc_play_{n}.press' for n in ('sub9death', 'attack_card', 'attack_robot1')}
    unrepresented = {w[len('route '):-len(' has no milestone')] for w in warnings}
    assert unrepresented - foreign == p21_pending
    long = next(e for e in doc['milestones'] if e['id'] == 'long-play')
    assert len(long['_presses']) == 80176
    assert hashlib.sha256(rc.pressscript.format_script(long['_presses']).encode()).hexdigest() == long['input_sha256']
    # Captured inputs stay beneath the per-file hygiene cap; no hidden dependence on another worktree.
    assert all((ROOT / f).stat().st_size < 512 * 1024 for f in long['press_files'])
    assert len([e for e in doc['milestones'] if e['id'].endswith('-continue') and e['id'].startswith('stage')]) == 31
    for e in doc['milestones']:
        for p in e['_presses']:
            if p['spec'].startswith('pass:'):
                assert int(p['spec'][5:]) <= e['frames']
        assert e.get('checks') or e.get('windows') or e.get('card')


def test_route_with_a_short_hold_loads(tmp_path):
    # pc_game takes a 1-pass hold; the routes after flutter2 carry m7-pcplay7's `UP,3` (m7-pcplay12)
    e = entry()
    del e['presses']
    e['press_file'] = 'config/pc_play_short.press'
    p = manifest(tmp_path, [e])
    (tmp_path / 'config/pc_play_short.press').write_text('pass:2 UP,3\npass:6 CROSS,1\n')
    doc, warnings = rc.load(p, tmp_path)
    assert warnings == []
    assert [x['hold'] for x in doc['milestones'][0]['_presses']] == [3, 1]
    assert rc.pressscript.format_script(doc['milestones'][0]['_presses'], min_hold=rc.MIN_HOLD).splitlines() == ['pass:2 UP,3', 'pass:6 CROSS,1']


def test_new_route_warns_but_still_loads(tmp_path):
    p = manifest(tmp_path)
    (tmp_path / 'config/pc_play_future.press').write_text('pass:1 START\n')
    doc, warnings = rc.load(p, tmp_path)
    assert len(doc['milestones']) == 1
    assert warnings == ['route config/pc_play_future.press has no milestone']


def test_new_route_warning_keeps_success_exit(tmp_path, monkeypatch, capsys):
    p = manifest(tmp_path)
    (tmp_path / 'config/pc_play_future.press').write_text('pass:1 START\n')
    monkeypatch.setattr(rc, 'ROOT', tmp_path)
    monkeypatch.setattr(rc, 'run_local', lambda *args: 0)
    monkeypatch.setattr(rc, 'check_timing_option', lambda *args: None)
    assert rc.main(['--config', str(p), '--no-build', '--program', sys.executable]) == 0
    assert 'WARN route config/pc_play_future.press' in capsys.readouterr().out


@pytest.mark.parametrize('mutate', [
    lambda e: e.update(frames=0),
    lambda e: e.update(start='missing'),
    lambda e: e.update(press_file='../foreign.press'),
    lambda e: e.update(press_count=2),
    lambda e: e.update(input_sha256='bad'),
    lambda e: e['checks'][0].update(facts={'bogus': 3}),
    lambda e: e['checks'][0].update(facts={'hp': [80, 70]}),
    lambda e: e['checks'][0].update(evidence=''),
    lambda e: e['checks'][0].update(pass_=21, **{'pass': 21}),
    lambda e: e.update(card={'generate': True, 'at': 19, 'files': 1}),
    lambda e: e.update(card={'generate': True, 'at': 0, 'files': 1}),
    lambda e: e.update(card={'generate': True, 'at': 21, 'files': 1}),
    lambda e: e.update(card={'generate': True, 'at': 20, 'files': 16}),
])
def test_bad_expectation_is_setup_error(tmp_path, mutate):
    e = entry()
    mutate(e)
    with pytest.raises(ValueError):
        rc.load(manifest(tmp_path, [e]), tmp_path)


def test_dependency_must_produce_card(tmp_path):
    e = entry()
    other = {**entry(), 'id': 'second', 'start': 'first'}
    with pytest.raises(ValueError, match='produces no card'):
        rc.load(manifest(tmp_path, [e, other]), tmp_path)


def test_fact_missing_and_wrong_mutants_fail():
    checks = entry()['checks']
    assert rc.wrong_fact(checks, 'S pass=20 stage=0 hp=80\n') is None
    assert 'hp=70' in rc.wrong_fact(checks, 'S pass=20 stage=0 hp=70\n')
    assert 'missing state probe' in rc.wrong_fact(checks, '')
    checks[0]['facts'] = {'x': [-16, 16]}
    assert rc.wrong_fact(checks, 'S pass=20 x=-16\n') is None
    assert 'x=17' in rc.wrong_fact(checks, 'S pass=20 x=17\n')
    with pytest.raises(ValueError, match='duplicate probe'):
        rc.samples('S pass=20 hp=80\nS pass=20 hp=80\n')


def args(program):
    return Namespace(program=program, cue=None, chd=None, cd_timing='off', jobs=2, timeout=1)


@pytest.fixture
def isolated(tmp_path, monkeypatch):
    monkeypatch.setattr(rc, 'ROOT', tmp_path)
    monkeypatch.setattr(rc.gr, 'disc_args', lambda *args: ['--cue', 'fake.cue'])
    work = tmp_path / 'work'
    work.mkdir()
    e = entry()
    e['_presses'] = rc.pressscript.parse_script('\n'.join(e['presses']))
    return tmp_path, work, e


def fake_program(root, lines, code=0):
    p = root / 'fake'
    p.write_text('#!/usr/bin/env python3\nimport sys\nfrom pathlib import Path\n'
                 f'lines={lines!r}\n'
                 'if "--jev-log" in sys.argv:\n'
                 ' Path(sys.argv[sys.argv.index("--jev-log")+1]).write_text("\\n".join(s for s in lines.splitlines() if s.startswith("S ")))\n'
                 f'print(lines, flush=True)\nraise SystemExit({code})\n')
    p.chmod(0o700)
    return p


GOOD = 'pc_game: press 1 pass:2 START down at pass=2\nS pass=20 stage=0 hp=80\npc_game: frames 20 reached'


@pytest.mark.parametrize('text, code, expected', [
    (GOOD, 0, True),
    (GOOD.replace('hp=80', 'hp=70'), 0, False),
    (GOOD.replace('press 1 ', 'press 0 '), 0, False),
    (GOOD.replace('frames 20 reached', 'frames 19 reached'), 0, False),
    (GOOD, 1, False),
    (GOOD.replace('S pass=20', 'other pass=20'), 0, False),
])
def test_actual_subprocess_false_pass_mutants(isolated, text, code, expected):
    root, work, e = isolated
    with rc.gr.smoke.terminate_guard() as guard:
        r = rc.run_one(e, args(fake_program(root, text, code)), work, {}, guard)
    assert r['pass'] is expected


def test_overlay_window_must_actually_load(isolated):
    root, work, e = isolated
    e['windows'] = [22]
    with rc.gr.smoke.terminate_guard() as guard:
        r = rc.run_one(e, args(fake_program(root, GOOD)), work, {}, guard)
    assert not r['pass'] and 'never loaded' in r['detail']


def test_command_is_null_sink_timing_opt_in_and_scratch_card(isolated):
    root, work, e = isolated
    a = args(root / 'pc_game')
    e['start'] = 'earlier'
    cmd = rc.command(e, a, work, {'earlier': root / 'own.mcd'})
    assert cmd[:3] == ['nice', '-n', '19']
    assert '--no-audio' in cmd and '--no-card2' in cmd and '--card1-scratch' in cmd
    assert cmd[cmd.index('--cd-timing') + 1] == 'off'
    a.cd_timing = 'cpu'
    cmd = rc.command(e, a, work, {'earlier': root / 'own.mcd'})
    assert cmd[cmd.index('--cd-timing') + 1] == 'cpu'


def test_timeout_kills_even_forked_descendant(isolated):
    root, work, e = isolated
    p = root / 'hang'
    p.write_text('#!/usr/bin/env python3\nimport os,signal,time\n'
                 'signal.signal(signal.SIGTERM, signal.SIG_IGN)\n'
                 'pid=os.fork()\n'
                 'if pid == 0:\n open("child.pid","w").write(str(os.getpid()))\n'
                 'while True: time.sleep(.05)\n')
    p.chmod(0o700)
    a = args(p)
    a.timeout = .2
    with rc.gr.smoke.terminate_guard() as guard:
        result = rc.run_one(e, a, work, {}, guard)
    assert not result['pass'] and 'timed out' in result['detail']
    pid = int((root / 'child.pid').read_text())
    status = Path(f'/proc/{pid}/stat')
    assert not status.exists() or status.read_text().split()[2] == 'Z'


def test_card_seal_and_file_count_mutants(tmp_path):
    p = tmp_path / 'card.mcd'
    assert rc.card_error(p, 1) == 'card was not written'
    card = bytearray(131072)
    card[128:132] = (0x51).to_bytes(4, 'little')
    card[138:158] = b'BASLUS-00603-DASH00\0'
    card[8192:8192 + rc.savesum_check.IMAGE] = rc.savesum_check.seal(bytes(rc.savesum_check.IMAGE))
    p.write_bytes(card)
    assert rc.card_error(p, 1) is None
    assert 'expected' in rc.card_error(p, 2)
    card[8192 + 120] ^= 1
    p.write_bytes(card)
    assert 'invalid save seal' in rc.card_error(p, 1)


def test_farm_script_builds_only_game_and_one_runner():
    a = args(ROOT / 'build/pc/pc_game')
    text = rf.script(a, '--chd')
    assert 'ninja -f build/pc/build.ninja -j8 build/pc/pc_game' in text
    assert text.count('tools/pc/release_check.py') == 1
    assert '--no-build' in text and '--jobs 2' in text
    assert '--cd-timing off' in text and 'pc-san' not in text
    assert subprocess.run(['bash', '-n'], input=text, text=True).returncode == 0
    a.cd_timing = 'cpu'
    assert '--cd-timing cpu' in rf.script(a, '--cue')


def test_local_build_caps_nested_builds_even_with_larger_inherited_limit(monkeypatch):
    calls = []
    monkeypatch.setenv('PC_JOBS', '16')
    monkeypatch.setattr(rc.subprocess, 'run', lambda cmd, **kw: calls.append((cmd, kw)))
    rc.build()
    assert len(calls) == 2
    assert all(cmd[:3] == ['nice', '-n', '19'] and kw['env']['PC_JOBS'] == '8' and kw['check'] for cmd, kw in calls)
    assert calls[1][0][-2:] == ['-j8', 'build/pc/pc_game']


@pytest.mark.parametrize('failed_upload, contradictory, expected', [(True, False, 2), (False, True, 2), (False, False, 0)])
def test_farm_cleanup_on_failure_and_success(tmp_path, monkeypatch, failed_upload, contradictory, expected):
    doc = dict(version=1, milestones=[entry()])
    class Build:
        rev = 'a' * 40
        dir = '/owned'
        job = 'abc123'
        cleaned = False
        def __init__(self, *args): pass
        def check_reachable(self): pass
        def stage(self, *args): pass
        def submit(self): return self.job
        def wait(self, *args): pass
        def status(self): return {'state': 'done', 'exit': 0, 'node': 'test'}
        def read(self, name):
            return {'status': '0', 'release.log': 'release-check: PASS\n',
                    'results.json': json.dumps({'revision': self.rev, 'results': [{'id': 'first', 'pass': not contradictory}]})}.get(name, '')
        def cleanup(self):
            Build.cleaned = True
            return []
    monkeypatch.setattr(rf.pb, 'Build', Build)
    monkeypatch.setattr(rf.pb, 'find_zstd', lambda: 'zstd')
    monkeypatch.setattr(rf.pb, 'make_pack', lambda root, p, z: p.write_bytes(b'pack'))
    monkeypatch.setattr(rf.gr, 'ROOT', tmp_path)
    monkeypatch.setattr(rf.gr, 'disc_args', lambda *args: ['--chd', 'disc.chd'])
    def upload(*args):
        if failed_upload: raise rf.ff.FarmError('injected upload failure')
    monkeypatch.setattr(rf, 'upload', upload)
    assert rf.run(args(tmp_path / 'build/pc/pc_game'), copy.deepcopy(doc)) == expected
    assert Build.cleaned


def test_existing_jev_probe_reads_release_facts(tmp_path):
    program = ROOT / 'build/pc/pc_game'
    if not program.exists():
        pytest.skip('build pc_game first')
    # The real output directory must obey the existing Jev build/ confinement.
    import tempfile
    with tempfile.TemporaryDirectory(dir=ROOT / 'build/pc') as d:
        log = Path(d) / 'probe.jev'
        p = subprocess.run([str(program), '--frames', '2', '--no-audio', '--no-card1', '--no-card2',
                            '--jev-log', str(log), '--jev-from', '1', '--jev-step', '1'],
                           cwd=ROOT, env={**os.environ, 'SDL_VIDEODRIVER': 'dummy', 'SDL_AUDIODRIVER': 'dummy'},
                           capture_output=True, text=True, timeout=10)
        assert p.returncode == 0, p.stderr
        rows = rc.samples(log.read_text())
        assert {1, 2} <= rows.keys()
        assert set('area step title flag1a flag0 flag4 flag605 flag606 flag608 flag609 flag7e1'.split()) <= rows[1].keys()


def test_optional_release_observer_fields_compare_only_when_shared():
    import jev_run
    base = {'pass': 5, 'stage': 0, 'hp': 80}
    newer = {**base, **{k: 0 for k in jev_run.OPTIONAL_KEYS}}
    old = {'states': [base], 'end': base}
    pc = {'states': [newer], 'end': newer}
    assert jev_run.compare_trajectories(old, pc) == []
    assert jev_run.compare_trajectories(pc, old) == []
    changed = {**newer, 'area': 1}
    assert jev_run.compare_trajectories(pc, {'states': [changed], 'end': changed})


def test_missing_game_timing_option_is_setup_error(monkeypatch):
    monkeypatch.setattr(rc.subprocess, 'run', lambda *a, **k: Namespace(stdout='', stderr='usage: pc_game'))
    with pytest.raises(ValueError, match='lacks --cd-timing off'):
        rc.check_timing_option(Path('old_pc_game'))
    monkeypatch.setattr(rc.subprocess, 'run', lambda *a, **k: Namespace(stdout='', stderr='--cd-timing off|cpu'))
    rc.check_timing_option(Path('new_pc_game'))
