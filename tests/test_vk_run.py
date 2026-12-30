"""tools/pc/win/vk_run.py: what it stages for the Windows steps and how it judges their logs (MJS faked), and its PowerShell scripts' text."""
from pathlib import Path
import re
import sys
import zipfile

import pytest

ROOT = Path(__file__).resolve().parents[1]
WIN = ROOT / 'tools/pc/win'
sys.path.insert(0, str(WIN))
import vk_run  # noqa: E402
from win_outputs import words, written  # noqa: E402
import test_shot_judge as shots  # noqa: E402

DIR = r'C:\MML1\mml-test'
GOOD = {'vkfail': ['vkfail: plain: ok no-device: ok', 'vkfail: PASS (1 starts, 0 failed)'],
        'vkrun': ['vkrun: control: window: ok', 'vkrun: PASS (1 checks, 0 failed)', 'vkrun-exit: 0']}
BAD = {
    'a failed check': lambda tag: [f'{tag}: x: y: FAIL', f'{tag}: FAIL (1 checks, 1 failed)', 'vkrun-exit: 1'],
    'a failed check under a PASS': lambda tag: [f'{tag}: x: y: FAIL (exit 3)', f'{tag}: PASS (1 checks, 0 failed)', 'vkrun-exit: 0'],
    'no verdict': lambda tag: [f'{tag}: x: y: ok', 'vkrun-exit: 0'],
    'two verdicts': lambda tag: [f'{tag}: PASS (1 checks, 0 failed)'] * 2 + ['vkrun-exit: 0'],
    'no output': lambda tag: [],
}


@pytest.fixture
def built(tmp_path, monkeypatch):
    build = tmp_path / 'build/win'
    (build / 'vktest').mkdir(parents=True)
    for name in ('pc_game.exe', 'pc_vkpresenttest.exe'):
        (build / name).write_bytes(b'MZ' + vk_run.VK_MARK)
    (build / 'pc_screencap.exe').write_bytes(b'MZ')
    monkeypatch.setattr(vk_run.rr, 'BUILD', build)
    monkeypatch.setattr(vk_run, 'OUT', build / 'vkrun')
    return build


def fake_step(monkeypatch, rc, log, change=None, probe=None):
    """The Windows step: its log, and the zip a run brings back: every picture of both runs, right, but for `change` (a name: other
    pixels, or None for no file). `probe`: the pictures of --first-switch instead, {name ending: pixels} over right ones."""
    seen = []

    def step(label, wdir, lines, **kw):
        seen.append((label, wdir, lines, kw))
        for path in kw.get('outputs', {}).values():
            if rc == 0:
                folder = Path(path).parent / 'made'
                folder.mkdir()
                for run in vk_run.shot_judge.RUNS:
                    if probe is None:
                        shots.write_run(folder, run, {k: v for k, v in (change or {}).items() if k.startswith(run)})
                    else:
                        title = shots.game(1)
                        shots.png(folder / f'{run}-title.ppm', title)
                        for name in vk_run.shot_judge.expected_probe(run):
                            pixels = shots.area(title, 640, 480) if name.endswith('window') else shots.area(title, *shots.SCREEN)
                            for ending, other in probe.items():
                                pixels = other if name.endswith(ending) else pixels
                            shots.bmp(folder / f'{name}.bmp', pixels)
                    (folder / f'{run}-err.txt').write_text('pc_game: joysticks=0\n')
                with zipfile.ZipFile(path, 'w') as z:
                    for file in sorted(folder.iterdir()):
                        z.write(file, file.name)
                        file.unlink()
                folder.rmdir()
        return rc, log
    monkeypatch.setattr(vk_run.rr.win, 'step', step)
    return seen


def test_failures_step(built, monkeypatch):
    seen = fake_step(monkeypatch, 0, GOOD['vkfail'])
    assert vk_run.main(['--dir', DIR, '--failures', '--rerun']) == 0
    (label, wdir, lines, kw), = seen
    assert (label, wdir) == ('vkfail', DIR) and lines[-1].endswith(r'-File bin\vk_failures.ps1') and kw['rerun']
    assert not kw.get('desktop') and not kw.get('home_only')       # no screen and no disc
    assert set(kw['inputs']) == {'bin/pc_vkpresenttest.exe', 'bin/vk_failures.ps1', 'vk/vk_failures.txt', 'vk/fakevk.dll', 'vk/fakevk_noentry.dll'}
    assert not any(vk_run.rr.DISC == path for path in kw['inputs'].values())


def test_the_programs_of_a_build_job(built, tmp_path, monkeypatch):
    other = tmp_path / 'job/win'
    other.mkdir(parents=True)
    seen = fake_step(monkeypatch, 0, GOOD['vkrun'])
    args = ['--dir', DIR, '--window', '--build', str(other)]
    assert vk_run.main(args) == 2 and seen == []        # never the programs of build/win instead
    (other / 'pc_game.exe').write_bytes(b'MZ job' + vk_run.VK_MARK)
    assert vk_run.main(args) == 2 and seen == []        # nor the capture program of build/win
    (other / 'pc_screencap.exe').write_bytes(b'MZ job')
    assert vk_run.main(args) == 0 and seen[0][3]['inputs']['bin/pc_screencap.exe'] == other / 'pc_screencap.exe'
    assert seen[0][3]['inputs']['bin/pc_game.exe'] == other / 'pc_game.exe'


def test_window_step(built, monkeypatch, capsys):
    old = built / 'vkrun/old.png'
    old.parent.mkdir()
    old.write_bytes(b'an earlier run')
    seen = fake_step(monkeypatch, 0, GOOD['vkrun'])
    assert vk_run.main(['--dir', DIR, '--window', '--seconds', '3']) == 0
    (label, _, lines, kw), = seen
    assert label == 'vkrun' and kw['desktop'] and kw['home_only'] and r'-File bin\vk_run.ps1 -Seconds 3 -Options "' in lines[0]
    # the script skips the opening scenes with START; both its runs draw with the original renderer (tests/test_original_callers.py)
    assert lines[0].endswith('"' + ' '.join(vk_run.original.options(renderer="original")) + '"') and lines[0].endswith('graphics.fix_flicker=off --renderer original"')
    assert lines[1] == 'echo vkrun-exit: %errorlevel%' and lines[2] == 'ver >nul'
    assert set(kw['inputs']) == {'bin/pc_game.exe', 'bin/pc_screencap.exe', 'bin/vk_run.ps1', f'disks/{vk_run.rr.DISC.name}'}
    # an earlier run's files are gone, the pictures are PNG for people, none is left as BMP
    names = sorted(p.name for p in (built / 'vkrun').iterdir())
    assert len(names) == 2 * (16 + 2) and 'vulkan-title-fullscreen.png' in names and 'old.png' not in names
    assert 'vulkan-title-fullscreen-copy.png' in names
    assert not [n for n in names if n.endswith(('.bmp', '.zip'))]
    said = capsys.readouterr().out
    assert said.count(' picture: ok (') == 32 and 'FAIL' not in said and 'all passed' in said
    assert 'vkrun: vulkan: title-fullscreen picture: ok (1280x360, 0.0 from vulkan-title-window)' in said


def test_the_wrong_first_full_screen_fails_under_a_script_that_passed(built, monkeypatch, capsys):
    """2026-12-29: the script said "title-fullscreen: ok (5120x1440, 52 colours)" and PASS for the old window in a black screen."""
    fake_step(monkeypatch, 0, GOOD['vkrun'], change={'vulkan-title-fullscreen': shots.old_window(shots.game(1), *shots.SCREEN)})
    assert vk_run.main(['--dir', DIR, '--window']) == 1
    said = capsys.readouterr().out
    assert 'vkrun: vulkan: title-fullscreen picture: FAIL (' in said and 'does not reach the top, bottom' in said
    assert said.count(' picture: ok') == 31 and 'vk_run: failed' in said
    assert (built / 'vkrun/vulkan-title-fullscreen.png').is_file()      # kept for whoever looks


def test_a_wrong_copy_from_the_screen_is_said_and_does_not_fail(built, monkeypatch, capsys):
    """The copy shows the old window, the display's picture the full screen: a player sees the display."""
    fake_step(monkeypatch, 0, GOOD['vkrun'], change={'vulkan-title-fullscreen-copy': shots.old_window(shots.game(1), *shots.SCREEN)})
    assert vk_run.main(['--dir', DIR, '--window']) == 0
    said = capsys.readouterr().out
    assert 'vkrun: vulkan: title-fullscreen-copy picture: wrong (' in said and 'does not reach the top, bottom' in said
    assert said.count(' picture: ok') == 31 and 'FAIL' not in said and 'vk_run: all passed' in said


def test_a_wrong_display_picture_fails_beside_a_right_copy(built, monkeypatch, capsys):
    """The nearest case the forgiven copy must not cover: the same wrong picture under the display's name."""
    fake_step(monkeypatch, 0, GOOD['vkrun'], change={'control-room-fullscreen': shots.old_window(shots.game(3), *shots.SCREEN)})
    assert vk_run.main(['--dir', DIR, '--window']) == 1
    said = capsys.readouterr().out
    assert 'vkrun: control: room-fullscreen picture: FAIL (' in said and 'room-fullscreen-copy picture: ok' in said


@pytest.mark.parametrize('name', ['control-room-restored', 'vulkan-menu-window-again', 'vulkan-title-fullscreen-copy'])
def test_a_missing_picture_fails(built, monkeypatch, capsys, name):
    fake_step(monkeypatch, 0, GOOD['vkrun'], change={name: None})
    assert vk_run.main(['--dir', DIR, '--window']) == 1
    assert f"{name.split('-', 1)[1]} picture: FAIL (no picture)" in capsys.readouterr().out


def test_a_picture_of_no_run_fails(built, monkeypatch, capsys):
    """Each run's pictures are expected once, in one list of both runs: the control's are not strangers to the Vulkan run's list,
    and a picture that belongs to neither fails."""
    fake_step(monkeypatch, 0, GOOD['vkrun'], change={'vulkan-stuck': shots.area(shots.game(1), 640, 480)})
    assert vk_run.main(['--dir', DIR, '--window']) == 1
    said = capsys.readouterr().out
    assert said.count(' picture: ok') == 32 and said.count('FAIL') == 1
    assert 'vkrun: run: vulkan-stuck picture: FAIL (a picture nobody expects)' in said


def test_no_capture_program_is_a_setup_error(built, monkeypatch, capsys):
    seen = fake_step(monkeypatch, 0, GOOD['vkrun'])
    (built / 'pc_screencap.exe').unlink()
    assert vk_run.main(['--dir', DIR, '--window']) == 2 and 'pc_screencap.exe is missing' in capsys.readouterr().err and seen == []


def test_first_switch_says_which_capture_is_wrong(built, monkeypatch, capsys):
    """A copy from the screen that shows the old window is said and does not fail; the display's picture decides."""
    old = shots.old_window(shots.game(1), *shots.SCREEN)
    seen = fake_step(monkeypatch, 0, GOOD['vkrun'], probe={'at1-copy1': old, 'at3-copy1': old})
    assert vk_run.main(['--dir', DIR, '--first-switch']) == 0
    assert seen[0][2][0].endswith('" -Probe') and seen[0][3]['desktop']
    said = capsys.readouterr().out
    assert said.count(' picture: wrong (') == 4 and said.count(' picture: ok') == 2 * 13 - 4 and 'FAIL' not in said
    assert 'vkrun: vulkan: full-at1-copy1 picture: wrong (' in said and 'vkrun: vulkan: full-at1-display picture: ok (' in said


def test_first_switch_fails_when_the_display_is_wrong(built, monkeypatch, capsys):
    old = shots.old_window(shots.game(1), *shots.SCREEN)
    fake_step(monkeypatch, 0, GOOD['vkrun'], probe={'at5-display': old})
    assert vk_run.main(['--dir', DIR, '--first-switch']) == 1
    assert capsys.readouterr().out.count(' picture: FAIL (') == 2


def test_first_switch_needs_every_picture(built, monkeypatch, capsys):
    fake_step(monkeypatch, 0, GOOD['vkrun'], probe={})
    assert vk_run.main(['--dir', DIR, '--first-switch']) == 0
    seen = fake_step(monkeypatch, 0, GOOD['vkrun'], change={})      # a whole window run's pictures are not the probe's
    assert vk_run.main(['--dir', DIR, '--first-switch']) == 1
    assert 'full-at8-copy2 picture: FAIL (no picture)' in capsys.readouterr().out and seen


@pytest.mark.parametrize('mode,tag', [('--failures', 'vkfail'), ('--window', 'vkrun')])
@pytest.mark.parametrize('why', list(BAD))
def test_a_log_without_a_clean_pass_fails(built, monkeypatch, mode, tag, why):
    fake_step(monkeypatch, 0, BAD[why](tag))
    assert vk_run.main(['--dir', DIR, mode]) == 1


@pytest.mark.parametrize('mode,tag', [('--failures', 'vkfail'), ('--window', 'vkrun')])
def test_a_failed_job_fails(built, monkeypatch, mode, tag):
    fake_step(monkeypatch, 1, GOOD[tag])
    assert vk_run.main(['--dir', DIR, mode]) == 1


def test_window_script_that_exits_1_fails(built, monkeypatch):
    """The step itself ends with 0 so that the pictures come back; the script's exit code still counts."""
    fake_step(monkeypatch, 0, GOOD['vkrun'][:-1] + ['vkrun-exit: 1'])
    assert vk_run.main(['--dir', DIR, '--window']) == 1


@pytest.mark.parametrize('mode,name', [('--failures', 'pc_vkpresenttest.exe'), ('--window', 'pc_game.exe')])
def test_a_program_without_vulkan_is_a_setup_error(built, monkeypatch, capsys, mode, name):
    seen = fake_step(monkeypatch, 0, [])
    (built / name).write_bytes(b'MZ')
    assert vk_run.main(['--dir', DIR, mode]) == 2 and 'built without Vulkan' in capsys.readouterr().err
    (built / name).unlink()
    assert vk_run.main(['--dir', DIR, mode]) == 2 and 'is missing' in capsys.readouterr().err
    assert seen == []


def test_scheduler_and_folder_errors_are_setup_errors(built, monkeypatch, capsys):
    def step(*a, **kw):
        raise vk_run.rr.win.SetupError('MJS submit failed')
    monkeypatch.setattr(vk_run.rr.win, 'step', step)
    assert vk_run.main(['--dir', DIR, '--failures']) == 2
    assert vk_run.main(['--dir', r'C:\Users\me', '--failures']) == 2 and 'task folder' in capsys.readouterr().err


@pytest.mark.parametrize('args', [[], ['--failures', '--window'], ['--window', '--first-switch'], ['--window', '--seconds', '0'], ['--window', '--seconds', '6']])
def test_usage(args):
    with pytest.raises(SystemExit) as err:
        vk_run.main(['--dir', DIR, *args])
    assert err.value.code == 2


def test_the_mark_is_in_the_source():
    assert vk_run.VK_MARK.decode() in (ROOT / 'src/pc/gpu/vk/vk_device.c').read_text()


@pytest.mark.parametrize('name', ['vk_run.ps1', 'vk_failures.ps1'])
def test_scripts_are_ascii_and_hide_no_parameter(name):
    """Windows PowerShell reads a file without a mark in the PC's own code page; its variable names have no case."""
    text = (WIN / name).read_text(encoding='ascii')
    code = '\n'.join(line for line in text.splitlines() if not line.lstrip().startswith('#'))
    spelling = {}
    for used in re.findall(r'\$(?:script:)?(\w+)', code):
        spelling.setdefault(used.lower(), set()).add(used)
    assert {k: v for k, v in spelling.items() if len(v) > 1} == {}


def test_the_failure_script_handles_every_loader_and_outcome():
    text = (WIN / 'vk_failures.ps1').read_text()
    rows = [line.split('|') for line in (ROOT / 'tests/vk_failures.txt').read_text().splitlines() if line and not line.startswith('#')]
    for word in {row[0].strip() for row in rows} | {row[3].strip() for row in rows}:
        assert f"'{word}' {{" in text, word


def test_the_window_script_waits_for_lines_the_game_prints():
    text = (WIN / 'vk_run.ps1').read_text()
    waits = re.findall(r"Wait-Line \$log '([^']+)'", text)
    said = ['pc_game: dumped moment cd:9+400 (320x240) to x.ppm: pass=3817 cd=9 since=400',
            'pc_game: stage visit pass=3818 stage=0 win=20 area=0 play=0 input=0',
            'pc_game: stage visit pass=7337 stage=0 win=19 area=0 play=1 input=0',
            'pc_game: stage visit pass=7400 stage=0 win=19 area=1 play=1 input=0']
    assert len(waits) == len(said) and all(re.search(w, line) for w, line in zip(waits, said))
    assert '--dump-at cd:9+400 ' in text
    source = (ROOT / 'src/pc/game/pc_main.c').read_text() + (ROOT / 'src/pc/game/frontend.c').read_text()
    assert 'pc_game: dumped moment %s (' in source and 'pc_game: stage visit pass=%u stage=%d win=%u area=%d play=%d input=%d' in source


def test_the_window_script_reads_the_capture_programs_line():
    """vk_run.ps1 takes its pictures with pc_screencap.exe, never by a copy from the screen (Copy-Screen's lie beside them),
    and its pattern fits the line the program prints."""
    text = (WIN / 'vk_run.ps1').read_text()
    source = (ROOT / 'src/pc/win/screen_capture_win.c').read_text()
    pattern, = set(re.findall(r"-match '(\^screencap: [^']+)'", text))
    assert 'printf("screencap: %dx%d colours=%u\\n", w, h, colours);' in source
    assert re.search(pattern, 'screencap: 5120x1440 colours=217') and not re.search(pattern, 'screencap: no picture from the display in 2000 ms')
    shoot = text.split('function Shoot(', 1)[1].split('\nfunction ', 1)[0]
    assert '& $cap $file' in shoot and 'CopyFromScreen' not in shoot and '$code -ne 0' in shoot
    assert text.count('CopyFromScreen(') == 1 and 'function Copy-Screen(' in text
    assert "bin\\pc_screencap.exe'" in text


def test_the_window_script_starts_the_game_itself():
    """The renderer's line must be in the file while the game runs (m7-winfull20a, B): the script starts the game with its own class,
    which writes each line at once, and the game gives its error output no buffer on Windows (that buffer was the cause)."""
    text = (WIN / 'vk_run.ps1').read_text()
    code = '\n'.join(line for line in text.splitlines() if not line.lstrip().startswith(('#', '//')))
    assert "$script:game = [Game]::Start((Join-Path $play 'pc_game.exe'), $arguments, $play, $log, $err)" in code
    assert 'w.AutoFlush = true;' in code and 'FileShare.ReadWrite' in code
    # the one Start-Process left is -Probe's comparison of the two starts
    starts = [line for line in code.splitlines() if re.search(r'Start-Process\s+-', line) and 'Write-Output' not in line]
    assert len(starts) == 1 and '$env:ComSpec' in starts[0]
    assert "$said = Wait-Line $err '^pc_game: video=\\S+ renderer=\\S+ ' 20" in code
    # the game: no buffer for stderr on Windows, before its first line
    main = (ROOT / 'src/pc/game/pc_main.c').read_text().split('\nint main(int argc, char **argv) {\n', 1)[1]
    first = main.index('#ifdef _WIN32\n')
    assert main.index('    setvbuf(stderr, NULL, _IONBF, 0);\n#endif\n') > first and 'printf(' not in main[:first] and first == 0


def test_the_window_script_keeps_to_its_own_folders():
    text = (WIN / 'vk_run.ps1').read_text()
    for name in ('XDG_CONFIG_HOME', 'XDG_DATA_HOME', 'HOME'):
        assert f'$env:{name} = ' in text
    assert 'APPDATA' not in text and 'USERPROFILE' not in text


def script_command(text, here):
    """vk_run.ps1's command line for the program with the task folder HERE, its strings filled in as PowerShell does, and the folder of its pictures."""
    line, = re.findall(r'^    \$arguments = "(.*)"$', text, re.M)
    out_name, = re.findall(r"^\$out = Join-Path \$here '([^']+)'$", text, re.M)
    out = here + '\\' + out_name
    line, joins = re.subn(r'\$\(Join-Path \$out "\$name-title\.ppm"\)', lambda m: out + r'\control-title.ppm', line)
    assert joins == 1
    for name, value in (('Options', '--renderer original'), ('here', here), ('Disc', here + r'\disks\MEGAMAN_LEGENDS.chd')):
        line = line.replace('$' + name, value)
    line = line.replace('`"', '"')
    assert '$' not in line and '`' not in line, line
    return line, out


def title_picture(text, here):
    """Where the program writes the script's one output file; AssertionError where it refuses it. It lies in a folder of its own, $play."""
    line, out = script_command(text, here)
    file, = written(here, [rf'"{here}\vkrun x y\pc_game.exe" {line}'])
    assert str(file) == out + r'\control-title.ppm'
    return words(line)


HERES = [DIR, r'C:\MML1\mml a task', r'C:\Users\A B\mml']     # the tool itself takes the first only; the script is right for a space too


@pytest.mark.parametrize('here', HERES)
def test_the_title_picture_lies_under_the_data_root(here):
    text = (WIN / 'vk_run.ps1').read_text()
    args = title_picture(text, here)
    assert args[args.index('--data-root') + 1] == here and args[args.index('--chd') + 1] == here + r'\disks\MEGAMAN_LEGENDS.chd'
    # the program lies in $play and starts there (the third argument of the script's own start is the working folder)
    assert "[Game]::Start((Join-Path $play 'pc_game.exe'), $arguments, $play, $log, $err)" in text
    assert 'p.StartInfo.Arguments = arguments; p.StartInfo.WorkingDirectory = folder;' in text


@pytest.mark.parametrize('here,old,new', [
    (DIR, ' --data-root `"$here`"', ''),                                    # the fault of 12-29: the root is $play
    (DIR, ' --data-root `"$here`"', r' --data-root `"$here\bin`"'),
    (HERES[1], ' --data-root `"$here`"', ' --data-root $here'),             # no quotes, and a space in the name
    (DIR, r"'build\vkrun'", "'vkrun'")])                                    # pictures outside build/
def test_a_wrong_root_is_refused(here, old, new):
    text = (WIN / 'vk_run.ps1').read_text()
    assert text.count(old) == 1
    with pytest.raises(AssertionError, match='not under'):
        title_picture(text.replace(old, new), here)


def renderer_wait(text):
    """The pattern the script waits for in the game's error output before it judges the renderer line; that the judgement needs it."""
    (pattern, limit), = re.findall(r"^        \$said = Wait-Line \$err '([^']+)' (\d+)$", text, re.M)
    assert 5 <= int(limit) <= 30        # the title comes after about 115 s
    order = [text.index(part) for part in ("Check 'window'", '$said = Wait-Line ', '$renderer = @(Read-Log $err', "Check 'renderer' ($said -and ")]
    assert order == sorted(order)
    return pattern


@pytest.mark.parametrize('line', ['pc_game: video=windows renderer=vulkan (Intel(R) Iris(R) Xe Graphics)',       # MJS 261229-190327-1198c4, both runs
                                  'pc_game: video=windows renderer=direct3d11 startup=default'])
def test_the_renderer_is_judged_on_its_whole_name(line):
    pattern = renderer_wait((WIN / 'vk_run.ps1').read_text())
    name_ends = line.index(' ', line.index('renderer='))
    # the log is read while it is written: "renderer=vul" would pass the control's "not vulkan"
    assert [n for n in range(len(line) + 1) if re.search(pattern, line[:n])] == list(range(name_ends + 1, len(line) + 1))
    assert not re.search(pattern, 'pc_game: joysticks=0')


def test_the_renderer_lines_are_the_source_s():
    source = (ROOT / 'src/pc/sdl/video.c').read_text()
    assert '"pc_game: video=%s renderer=vulkan (%s)\\n"' in source and '"pc_game: video=%s renderer=%s startup=%s\\n"' in source


def test_a_script_that_does_not_wait_is_refused():
    text = (WIN / 'vk_run.ps1').read_text()
    for old, new in ((re.search(r'^        \$said = .*\n', text, re.M).group(), ''), ('($said -and ', '(')):
        assert text.count(old) == 1
        with pytest.raises((AssertionError, ValueError)):
            renderer_wait(text.replace(old, new))
