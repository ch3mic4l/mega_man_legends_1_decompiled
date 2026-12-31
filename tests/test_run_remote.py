"""Windows routing and returned artifacts with an in-memory scheduler."""
import json
from pathlib import Path
import subprocess
import sys

import pytest

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'tools/pc/win'))
import win_window
import card_run
import mjs_win as win
import release_replay as replay
import run_remote as rr
from win_outputs import astray, without_root

DIR = r'C:\MML1\mml-test'


@pytest.mark.parametrize('desktop', [True, False])
def test_submit_and_collect(tmp_path, monkeypatch, desktop):
    monkeypatch.setenv('MML_TMPDIR', str(tmp_path))
    monkeypatch.setattr(win, 'SHARE', tmp_path)
    calls = []
    source = tmp_path / 'input.bin'
    source.write_bytes(b'input')
    output = tmp_path / 'hash'
    returned = tmp_path / 'job-test/work/result-0'
    returned.parent.mkdir(parents=True)
    returned.write_bytes(b'returned')

    def run(cmd, **kw):
        calls.append(cmd)
        if cmd[0] == 'mjs':
            assert cmd[:10] == ['mjs', 'run', '-d', '--os', 'windows', '-c', '1', '-m', '1G', '-t']
            assert cmd[10] == '10m' and cmd[cmd.index('--key') + 1].startswith('mml-win-test-')
            assert ('--desktop' in cmd) == desktop and '--portable' not in cmd
            assert cmd[-2:] == ['--', 'win-step.cmd']
            batch = Path(cmd[-3]).read_text()
            assert f'cd /d "{DIR}"' in batch and 'result-0' in batch and 'game.exe' in batch
            assert cmd[cmd.index('--input') + 1] == str(source)
            for i, arg in enumerate(cmd):
                if arg == '--input':
                    staged = Path(cmd[i + 1])
                    (returned.parent / staged.name).write_bytes(staged.read_bytes())
            return subprocess.CompletedProcess(cmd, 0, 'job-test', '')
        assert cmd == [sys.executable, str(win.WAKE), 'job-test']
        return subprocess.CompletedProcess(cmd, 0)

    def inspect(cmd, **kw):
        if cmd == ['mjs', 'status', 'job-test', '--json']:
            return json.dumps({'state': 'done'})
        assert cmd == ['mjs', 'logs', 'job-test']
        return 'PASS\n'

    monkeypatch.setattr(win.subprocess, 'run', run)
    monkeypatch.setattr(win.subprocess, 'check_output', inspect)
    def submit(rerun=False):
        result = win.step('test', DIR, ['game.exe'], inputs={'bin/input.bin': source},
                          outputs={'build/game.hash': output}, desktop=desktop, rerun=rerun)
        assert result == (0, ['PASS']) and output.read_bytes() == b'returned'
        assert list(returned.parent.iterdir()) == [returned] and source.is_file()
        return calls[-2]

    first = submit()
    assert submit() == first  # MJS compares the entire submit, including the script path
    fresh = submit(rerun=True)
    assert fresh[fresh.index('--key') + 1] != first[first.index('--key') + 1]
    source.write_bytes(b'changed input')
    changed = submit()
    assert changed[changed.index('--key') + 1] != first[first.index('--key') + 1]


def test_tests_and_farm_refusal(monkeypatch):
    def step(label, folder, commands, *, inputs, rerun):
        assert label == 'tests' and folder == DIR and rerun
        assert set(inputs) == {f'bin/{n}.exe' for n in rr.TESTS} and r'bin\pc_cardtest.exe' in commands
        assert commands.index(r'if not exist build\pc mkdir build\pc') < commands.index(r'bin\pc_selftest.exe')
        assert commands.index(r'bin\pc_xatest.exe') < next(i for i, c in enumerate(commands) if 'play.args' in c)
        return 0, [n.replace('_', '-').replace('winpathstest', 'winpaths') + ': PASS' for n in rr.TESTS]

    monkeypatch.setattr(win, 'step', step)
    assert rr.main(['--no-build', '--tests', '--rerun', '--dir', DIR]) == 0
    with pytest.raises(SystemExit) as err:
        rr.main(['--farm'])
    assert err.value.code == 2


@pytest.mark.parametrize('mode,labels', [('game', ['game']), ('release', ['release']), ('paths', ['portable', 'explicit'])])
def test_game_modes(tmp_path, monkeypatch, mode, labels):
    (tmp_path / 'build').mkdir()
    monkeypatch.setattr(rr, 'ROOT', tmp_path)
    seen = []

    def linux(cmd, **kw):
        assert '--play' in cmd and set(rr.original.options(renderer='original')) <= set(cmd)      # both sides name 1.0's way
        Path(cmd[cmd.index('--ramhash') + 1]).write_bytes(b'hash')
        if '--dump-frame' in cmd:
            Path(cmd[-1]).write_bytes(b'frame')
        return subprocess.CompletedProcess(cmd, 0)

    def step(label, folder, commands, *, inputs, outputs, **kw):
        seen.append(label)
        assert folder == DIR and rr.DISC in inputs.values() and '--frames 600' in commands[-1]
        assert ' '.join(rr.original.options(renderer='original')) in commands[-1]
        assert ('--data-root' in commands[-1]) == (label in ('game', 'explicit'))
        # every fetched file is where the program writes it; with the other root none is
        assert astray(folder, commands, outputs) == []
        other = without_root(commands) if label in ('game', 'explicit') else [*commands[:-1], commands[-1] + f' --data-root {DIR}']
        assert astray(folder, other, outputs) == list(outputs) != []
        if label == 'release':
            assert commands[-1].startswith(r'release\pc_game.exe') and '--dump-frame 300' in commands[-1]
        for path in outputs.values():
            path.write_bytes(path.suffix[1:].encode())
        return 0, ['pc-winpaths: PASS', *config_line(commands)]

    monkeypatch.setattr(rr.subprocess, 'run', linux)
    monkeypatch.setattr(win, 'step', step)
    assert rr.main(['--no-build', '--dir', DIR, '--frames', '600', '--' + mode]) == 0
    assert seen == labels


REAL = r'C:\Users\someone\AppData\Roaming'


def config_line(commands):
    """What pc_game.exe prints for the environment the commands set: the rule of src/pc/game/user_paths.c, the signed-in person's folder
    where the step names no other, and none where the folder is not there (Windows gives a program only an existing one)."""
    env, made = {'HOME': '', 'APPDATA': REAL}, {REAL}
    for command in commands[:-1]:
        if command.startswith('set '):
            name, value = command[4:].split('=', 1)
            env[name] = value
        elif ' mkdir ' in command:
            made.add(DIR + '\\' + command.split(' mkdir ')[1])
    home = env['HOME'] + '/.config' if env['HOME'] else env['APPDATA'] if env['APPDATA'] in made else None
    return [f'pc_game: player config: {home}/mml-pc/config-2.0.ini'] if home else []


@pytest.mark.parametrize('says', [None, [], [f'pc_game: player config: {REAL}/mml-pc/config-2.0.ini'], 'twice'])
def test_paths_stays_out_of_the_real_player_folder(tmp_path, monkeypatch, capsys, says):
    """--paths starts without HOME, as a player does, in a person's folder of its own; a program that names another one, none or two fails."""
    (tmp_path / 'build').mkdir()
    monkeypatch.setattr(rr, 'ROOT', tmp_path)
    seen = []

    def linux(cmd, **kw):
        Path(cmd[cmd.index('--ramhash') + 1]).write_bytes(b'hash')
        return subprocess.CompletedProcess(cmd, 0)

    def step(label, folder, commands, *, outputs, **kw):
        good = config_line(commands)
        seen.append((label, commands, good))
        for path in outputs.values():
            path.write_bytes(b'hash')
        return 0, ['pc-winpaths: PASS', *(good if says is None else good * 2 if says == 'twice' else says)]

    monkeypatch.setattr(rr.subprocess, 'run', linux)
    monkeypatch.setattr(win, 'step', step)
    code = rr.main(['--no-build', '--dir', DIR, '--paths'])
    label, commands, good = seen[0]
    assert label == 'portable' and 'set HOME=' in commands
    assert good == [f'pc_game: player config: {DIR}\\person\\AppData\\Roaming/mml-pc/config-2.0.ini']
    for name in ('USERPROFILE', 'APPDATA', 'LOCALAPPDATA'):
        value = [c for c in commands if c.startswith(f'set {name}=')]
        assert len(value) == 1 and value[0].startswith(f'set {name}={DIR}\\person')
        assert commands.index(value[0]) < commands.index(r'bin\pc_winpathstest.exe')
    if says is None:
        assert code == 0 and [x[0] for x in seen] == ['portable', 'explicit']
    else:
        assert code == 1 and len(seen) == 1 and "the player folder is not the step's own" in capsys.readouterr().out


def test_card_and_replay(tmp_path, monkeypatch):
    (tmp_path / 'build').mkdir()
    monkeypatch.setattr(rr, 'ROOT', tmp_path)
    monkeypatch.setattr(sys, 'argv', ['card_run.py', '--tests', '--dir', DIR])
    calls = []

    def step(label, folder, commands, **kw):
        assert folder == DIR
        calls.append((label, commands, kw))
        return 0, ['pc-cardtest: PASS']

    monkeypatch.setattr(win, 'step', step)
    assert card_run.main() == 0
    assert calls[0][1] == [r'bin\pc_cardtest.exe']
    monkeypatch.setenv(replay.SIDE, 'windows')
    monkeypatch.setenv(replay.FOLDER, DIR)
    press = tmp_path / 'one.press'
    assert replay.play(['--play', '--chd', 'disc.chd', '--press-file', str(press)]) == 0
    assert calls[1][0] == 'replay' and r'bin\pc_game.exe --data-root' in calls[1][1][-1]
    assert astray(DIR, calls[1][1], calls[1][2]['outputs']) == []
    assert astray(DIR, without_root(calls[1][1]), calls[1][2]['outputs']) == ['build/' + tmp_path.name + '-one.hash']
    assert press in calls[1][2]['inputs'].values() and press.with_suffix('.hash') in calls[1][2]['outputs'].values()


def test_unsafe_folder():
    with pytest.raises(win.SetupError):
        win.folder(DIR + r'\..')


@pytest.mark.parametrize('tool', [rr, win, card_run, replay, win_window])
def test_no_direct_transport(tool):
    import ast
    import inspect
    tree = ast.parse(inspect.getsource(tool))
    assert not any(isinstance(node, ast.Constant) and node.value in ('ssh', 'scp') for node in ast.walk(tree))

@pytest.mark.parametrize('fault, message', [
    (None, None), ('differ', '2.0 cards differ after Continue'), ('changed', 'Continue unexpectedly changed image'),
    ('missing', 'wrote no 2.0 card'), ('stale', 'remove task-owned previous run')])
def test_card_route(monkeypatch, tmp_path, fault, message):
    monkeypatch.setattr(rr, 'ROOT', tmp_path)
    monkeypatch.setattr(sys, 'argv', ['card_run.py', '--route', '--dir', DIR])
    cards = tmp_path / 'build/pc/cards'
    cards.mkdir(parents=True)
    name = 'wincard1-parity.mcd'
    data = bytes(131072)
    played = bytearray(data)
    played[8192 + 0x1F00:8192 + 0x1F04] = b'MMLX'        # 2.0 marks the import in the save block's spare bytes
    if fault == 'changed':
        played[8192 + 0x1EFF] = 1                         # the last byte of the game's own save
    labels = []

    def step(label, folder, commands, *, inputs, outputs, **kw):
        assert folder == DIR and kw == {'home_only': True, 'rerun': False, 'memory': '2G', 'limit': '30m'}
        labels.append(label)
        cardpath = 'build/pc/cards/' + name
        assert astray(folder, commands, outputs) == [] and f' --data-root {DIR} ' in commands[0]
        if label == 'win-save':
            assert rr.DISC in inputs.values()
            assert '--save-at pass:87281 0 --save-card ' + name in commands[0]
            assert astray(folder, without_root(commands), outputs) == [cardpath]     # it would lie in bin/build/pc/cards/
            outputs[cardpath].write_bytes(data)
        else:
            assert '--card1 ' + cardpath in commands[0]
            assert inputs[cardpath].read_bytes() == data
            assert list(outputs) == ['build/pc/cards/wincard1-parity-2.0.mcd']
            outputs['build/pc/cards/wincard1-parity-2.0.mcd'].write_bytes(played)
        return 0, ['stage visit stage=5']

    def linux(cmd, *, stdout, **kw):
        if '--save-card' in cmd:
            (cards / name).write_bytes(data)
        elif fault != 'missing':
            (cards / 'wincard1-parity-2.0.mcd').write_bytes(data if fault == 'differ' else played)
        stdout.write('stage visit stage=5\n')
        return subprocess.CompletedProcess(cmd, 0)

    if fault == 'stale':
        (cards / 'wincard1-parity-2.0.mcd').write_bytes(played)
    monkeypatch.setattr(win, 'step', step)
    monkeypatch.setattr(card_run.subprocess, 'run', linux)
    if message:
        with pytest.raises(RuntimeError, match=message):
            card_run.main()
    else:
        assert card_run.main() == 0 and labels == ['win-save', 'win-continue']


def test_first_look_staging(monkeypatch, tmp_path):
    (tmp_path / 'pc_game.exe').touch()
    monkeypatch.setattr(rr, 'BUILD', tmp_path)
    monkeypatch.setattr(win_window, 'OUT', tmp_path)

    def step(label, folder, commands, *, inputs, rerun, home_only):
        assert home_only is True
        assert (label, folder, commands) == ('first-look', DIR, ['exit /b 0'])
        assert set(inputs) == {'bin/pc_game.exe', 'disks/' + rr.DISC.name, 'first_look.bat'}
        return 0, []

    monkeypatch.setattr(win, 'step', step)
    assert win_window.main(['--no-build', '--dir', DIR, '--no-game', '--no-launcher']) == 0


@pytest.mark.parametrize('state,code,expected', [('failed', 1, 1), ('failed', 2, 2),
                                                  ('failed', 3, 1), ('lost', None, 2), ('running', None, 2)])
def test_program_failure(tmp_path, monkeypatch, state, code, expected):
    monkeypatch.setenv('MML_TMPDIR', str(tmp_path))
    monkeypatch.setattr(win, 'SHARE', tmp_path)
    monkeypatch.setattr(rr, 'BUILD', tmp_path)
    monkeypatch.setattr(rr, 'TESTS', ['game'])
    (tmp_path / 'game.exe').touch()
    work = tmp_path / 'job-test/work'
    work.mkdir(parents=True)

    def run(cmd, **kw):
        if cmd[0] == 'mjs':
            batch = Path(cmd[-3]).read_text().splitlines()
            assert batch.index('set "result=%errorlevel%"') + 1 == batch.index('if not "%result%"=="0" set "result=1"')
            (work / 'game.exe').touch()
            return subprocess.CompletedProcess(cmd, 0, 'job-test', '')
        return subprocess.CompletedProcess(cmd, 1)

    def inspect(cmd, **kw):
        if cmd[1] == 'status':
            return json.dumps(dict(state=state, exit=code, reason=state))
        return 'program exited 3'

    monkeypatch.setattr(win.subprocess, 'run', run)
    monkeypatch.setattr(win.subprocess, 'check_output', inspect)
    assert rr.main(['--no-build', '--tests', '--dir', DIR]) == expected
    assert (work / 'game.exe').exists() == (state == 'running')


def test_game_exit_three(tmp_path, monkeypatch):
    # Model cmd.exe's ERRORLEVEL after the game. Exercise the batch epilogue
    # and run_remote's ordinary --game path with the scheduler's resulting exit.
    monkeypatch.setenv('MML_TMPDIR', str(tmp_path))
    monkeypatch.setattr(win, 'SHARE', tmp_path)
    monkeypatch.setattr(rr, 'ROOT', tmp_path)
    monkeypatch.setattr(rr, 'BUILD', tmp_path)
    monkeypatch.setattr(rr, 'DISC', tmp_path / 'test.chd')
    rr.DISC.touch()
    (tmp_path / 'pc_game.exe').touch()
    (tmp_path / 'build').mkdir()
    (tmp_path / 'job-test/work').mkdir(parents=True)
    status = {}

    def run(cmd, **kw):
        if cmd[0] == 'mjs':
            lines = Path(cmd[-3]).read_text().splitlines()
            game = next(i for i, line in enumerate(lines) if line.startswith(r'bin\pc_game.exe '))
            assert lines[game + 1:game + 3] == ['set "result=%errorlevel%"', 'if not "%result%"=="0" set "result=1"']
            program_exit = 3
            status.update(state='failed', exit=int(program_exit != 0), reason='program failed')
            return subprocess.CompletedProcess(cmd, 0, 'job-test', '')
        if '--ramhash' in cmd:
            Path(cmd[cmd.index('--ramhash') + 1]).touch()
        return subprocess.CompletedProcess(cmd, 0)

    monkeypatch.setattr(win.subprocess, 'run', run)
    monkeypatch.setattr(win.subprocess, 'check_output',
                        lambda cmd, **kw: json.dumps(status) if cmd[1] == 'status' else 'game exit 3')
    assert rr.main(['--game', '--no-build', '--dir', DIR]) == 1


@pytest.mark.parametrize('hashes, readme, expected', [((b'h', b'h'), True, 0), ((b'h', b'x'), True, 1), ((b'h', b'h'), False, 1)])
def test_zip_proof(tmp_path, monkeypatch, capsys, hashes, readme, expected):
    # m7-relproc1 F4 (docs/release-audit-1.0.md step 5b): Expand-Archive of the staged zip, the disc beside the unpacked exe, the README
    # headless command, a 300-pass RAM hash compared with the Linux program, which writes under its own folder's build/
    import zipfile
    (tmp_path / 'build').mkdir()
    monkeypatch.setattr(rr, 'ROOT', tmp_path)
    top = 'mml-pc-1.0-windows-x86_64'
    archive = tmp_path / (top + '.zip')
    with zipfile.ZipFile(archive, 'w') as z:
        z.writestr(top + '/Mega Man Legends.exe', b'MZ')     # the release zip's program name (m7-rel10name1)
    unpacked = tmp_path / 'unpacked'
    unpacked.mkdir()
    seen = []

    def linux(cmd, **kw):
        assert cmd[0] == str(unpacked / 'Mega Man Legends') and cmd[cmd.index('--frames') + 1] == '300'
        out = Path(cmd[cmd.index('--ramhash') + 1])
        assert out.is_relative_to(unpacked / 'build')
        out.write_bytes(hashes[0])
        return subprocess.CompletedProcess(cmd, 0)

    def step(label, folder, commands, *, inputs, outputs, **kw):
        seen.append(label)
        assert folder == DIR and inputs == {f'zip/{archive.name}': archive, f'disc/{rr.DISC.name}': rr.DISC}
        text = '\n'.join(commands)
        assert f"Expand-Archive -LiteralPath 'zip\\{archive.name}' -DestinationPath 'zipproof'" in text
        assert fr'disks\us\{rr.DISC.name}' in text and r'".\Mega Man Legends.exe" --play --headless --frames 2 --card1-scratch' in text
        assert r'if not exist "zipproof\mml-pc-1.0-windows-x86_64\Mega Man Legends.exe" exit /b 1' in text
        assert '--frames 300 --ramhash build/zip.hash' in text and commands[-1] == f'cd /d "{DIR}"'
        assert list(outputs) == [f'zipproof/{top}/build/zip.hash'] and astray(folder, commands, outputs) == []
        assert astray(folder, [c for c in commands if not c.startswith('cd /d zipproof')], outputs) == list(outputs)
        for path in outputs.values():
            path.write_bytes(hashes[1])
        return 0, ['pc_game: frames 2 reached'] if readme else []

    monkeypatch.setattr(rr.subprocess, 'run', linux)
    monkeypatch.setattr(win, 'step', step)
    assert rr.main(['--dir', DIR, '--zip', str(archive), '--linux', str(unpacked / 'Mega Man Legends')]) == expected
    assert seen == ['zip']
    out = capsys.readouterr().out
    assert ('zip hash vs Linux: IDENTICAL (--frames 300)' in out) == (hashes[0] == hashes[1])


def test_zip_proof_refusals(tmp_path):
    assert rr.main(['--dir', DIR, '--zip', str(tmp_path / 'other.zip')]) == 2
    with pytest.raises(SystemExit):
        rr.main(['--dir', DIR, '--zip', str(tmp_path / 'other.zip'), '--tests'])
    with pytest.raises(SystemExit):
        rr.main(['--dir', DIR, '--linux', 'pc_game'])


def test_zip_program_name_is_dist_s():
    # m7-rel10name1: the zip proof looks for the program dist.py ships
    sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'tools/pc'))
    import dist
    assert rr.RELEASE_EXE == dist.RELEASE_EXE['windows']


def app_log():
    """What a good --app job prints (the lines of MJS 261227-105106-22da62, with the exit codes and lines added since)."""
    lines = ['processed file: bin']
    for i, (_, args, code, says) in enumerate(rr.app_steps()):
        if 'in-use' in args:
            lines.append('app-start: hold: ok, the card is open')
        lines.append(f'app-step {i} ')
        if '--app-suite' in args:
            lines += [f'win-cardhost: {rr.APP_HOST_CHECKS} checks, 0 failures (native files)', 'pc-cardtest: PASS (10213 checks)']
        else:
            lines += [s + (', and more' if s.endswith('ok') else '(0x4d)' if s.endswith('77 ') else '') for s in says]
        lines.append(f'app-exit {i} {code}')
        if 'in-use' in args:
            lines.append('app-exit hold 0')
    return lines + ['app-steps done']


def swap(lines, old, new):
    assert lines.count(old) == 1, old
    return [new if line == old else line for line in lines]


def test_app_verdict():
    good = app_log()
    assert rr.app_verdict(0, good) == 0
    assert rr.app_verdict(1, good) == 1
    for i in range(1, len(good)):      # each line counts: a step that is absent, silent or cut off is no pass
        assert rr.app_verdict(0, good[:i] + good[i + 1:]) == 1, good[i]
        assert rr.app_verdict(0, good[:i]) == 1, good[i]
    at = good.index('app-step 5 ') + 1
    assert rr.app_verdict(0, good[:at] + ['app-start: cut0: FAIL line 1: x (y)'] + good[at:]) == 1
    for i, (_, _, code, _) in enumerate(rr.app_steps()):
        assert rr.app_verdict(0, swap(good, f'app-exit {i} {code}', f'app-exit {i} 124')) == 1
        assert rr.app_verdict(0, swap(good, f'app-exit {i} {code}', f'app-exit {i} ')) == 1


def test_app_verdict_refuses_duplicate_and_out_of_order_steps(capsys):
    good = app_log()
    s1 = good.index('app-step 1 ')
    s2 = good.index('app-step 2 ')
    s3 = good.index('app-step 3 ')

    # Step 1 appears twice (a failed first attempt overwritten by a passing retry, or an exact repeat).
    retry = good[:s1] + ['app-step 1 ', 'app-start: write: FAIL', 'app-exit 1 1'] + good[s1:]
    assert rr.app_verdict(0, retry) == 1
    out = capsys.readouterr().out
    assert 'duplicate step(s) 1' in out and 'FAIL' in out and 'PASS' not in out

    repeated = good[:s2] + good[s1:s2] + good[s2:]
    assert rr.app_verdict(0, repeated) == 1
    out = capsys.readouterr().out
    assert 'duplicate step(s) 1' in out and 'FAIL' in out and 'PASS' not in out

    # Steps 1 and 2 swapped (every step present once and passing, but out of order).
    swapped = good[:s1] + good[s2:s3] + good[s1:s2] + good[s3:]
    assert rr.app_verdict(0, swapped) == 1
    out = capsys.readouterr().out
    assert 'step order' in out and 'FAIL' in out and 'PASS' not in out

    # Extra unrequested step number.
    extra = good[:-1] + ['app-step 99 ', 'app-exit 99 0', good[-1]]
    assert rr.app_verdict(0, extra) == 1
    out = capsys.readouterr().out
    assert 'step order' in out and 'FAIL' in out and 'PASS' not in out


def test_app_verdict_wants_the_held_cards_end():
    good = app_log()
    for bad in ('app-exit hold 23', 'app-exit hold 124', 'app-exit hold missing', 'app-exit hold '):  # failed after the lock was seen; no end
        assert rr.app_verdict(0, swap(good, 'app-exit hold 0', bad)) == 1, bad
    held = 'app-start: hold: ok, the card is open'  # opened only after the other start had asked
    late = [line for line in good if line != held]
    late.insert(late.index('app-exit hold 0'), held)
    assert rr.app_verdict(0, late) == 1


def test_app_verdict_wants_a_completed_save_in_each_loop():
    good = app_log()
    loops = [i for i, step in enumerate(rr.app_steps()) if 'settings-loop' in step[1]]
    assert len(loops) == 4
    for i in loops:
        a, b = good.index(f'app-step {i} '), good.index(f'app-exit {i} 126')
        stalled = good[:a + 1] + ['pc-applaunch: no completed save to interrupt after', f'app-exit {i} 124'] + good[b + 1:]
        assert rr.app_verdict(0, stalled) == 1
        assert rr.app_verdict(0, good[:a + 1] + good[b:]) == 1  # the exit code alone says nothing
    for word in ('settings-loop: ok', 'settings-check: ok', 'win-cardhost:'):  # none of them anywhere
        assert rr.app_verdict(0, [line for line in good if word not in line]) == 1, word


def test_app_verdict_wants_all_host_checks():
    good = app_log()
    line = next(s for s in good if s.startswith('win-cardhost: '))
    for bad in (f'win-cardhost: {rr.APP_HOST_CHECKS - 1} checks, 0 failures (x)', 'win-cardhost: 0 checks, 0 failures (x)',
                f'win-cardhost: {rr.APP_HOST_CHECKS} checks, 1 failures (x)', 'win-cardhost: SKIP CTRL_BREAK: an app has no console'):
        assert rr.app_verdict(0, swap(good, line, bad)) == 1, bad


def test_app_commands_check_every_start():
    commands = rr.app_commands(DIR)
    for i, (options, args, code, _) in enumerate(rr.app_steps()):
        at = commands.index(f'echo app-step {i}')
        assert args in commands[at + 1] and commands[at + 2:at + 5] == [
            'set "code=%errorlevel%"', f'echo app-exit {i} %code%', f'if not "%code%"=="{code}" set failed=1']
        assert ('--kill' in options) == ('settings-loop' in args)
    holder = next(i for i, c in enumerate(commands) if '--app-start hold' in c)
    other = next(i for i, c in enumerate(commands) if '--app-start in-use' in c)
    end = commands.index('if not "%hold%"=="0" set failed=1')
    assert holder < other < commands.index('set hold=missing') < end < commands.index('exit /b %failed%')
    assert commands[-1] == 'exit /b %failed%'
    assert not any(word in line for line in commands for word in ('reg ', 'Add-AppxPackage', 'net use', 'subst'))  # nothing is set up


def test_app_route(monkeypatch, tmp_path):
    calls = []
    monkeypatch.setattr(rr.win, 'step', lambda label, wdir, commands, **kw: calls.append((label, wdir, sorted(kw['inputs']))) or (0, app_log()))
    assert rr.run_app(DIR) == 0
    assert calls == [('app', DIR, ['bin/pc_applaunch.exe', 'bin/pc_cardtest.exe'])]
