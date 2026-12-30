"""Desktop jobs own the game and stop only their own launcher child."""
import sys
from pathlib import Path

import pytest

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'tools/pc/win'))
import win_window as ww
from win_outputs import astray, without_root


def test_desktop_modes(monkeypatch, tmp_path):
    monkeypatch.setattr(ww, 'OUT', tmp_path)
    monkeypatch.setattr(ww, 'ROOT', tmp_path)
    seen = []

    def step(name, folder, commands, **kw):
        assert kw['desktop']
        assert kw['home_only'] is True
        seen.append(name)
        if name == 'window':
            assert '--dump-frame 300 build/winwindow_300.png' in commands[-1]
            assert 'build/winwindow_300.png' in kw['outputs']
            return 0, []
        ps = kw['inputs']['probe.ps1'].read_text()
        assert 'Start-Process -PassThru' in ps and '$p.Kill()' in ps
        assert 'Get-Process pc_game' not in ps
        assert commands[-1].endswith('probe.ps1 2')
        return 0, ['window class=SDL_app visible=True']

    monkeypatch.setattr(ww.rr.win, 'step', step)
    assert ww.run_game(r'C:\MML1\mml-test', 600, [300], {}) == 1  # no Linux reference
    assert ww.run_launcher(r'C:\MML1\mml-test', 2, {}) == 0
    assert seen == ['window', 'launcher']


DIR = r'C:\MML1\mml-test'
STARTED = ['pc_game: video=windows renderer=direct3d11 startup=default', 'pc_game: audio=wasapi device=x']
# stderr of a developer pc_game built in another checkout (setup_error, src/pc/game/pc_main.c), and of an option it does not know (usage)
FOREIGN = "pc_game: setup error: the picture: --dump-frame 300: not under the repository's build/ directory: /b/build/winwindow (repository root /a)"
USAGE = 'pc_game: setup error: unknown option\nusage: pc_game --install-desktop\nusage: pc_game [--play]\n                [--cards]\n                [--a]\n                [--b]'


@pytest.fixture
def both(monkeypatch, tmp_path):
    """run_game() with a stand-in Windows step and a real child process as build/pc/pc_game: PICTURES of each side by vblank."""
    monkeypatch.setattr(ww, 'ROOT', tmp_path)
    monkeypatch.setattr(ww, 'OUT', tmp_path / 'build/winwindow')
    ww.OUT.mkdir(parents=True)
    (tmp_path / 'build/pc').mkdir()

    def run(windows, linux, *, rc=0, code=0, says='', log=STARTED, vblanks=(300, 1200)):
        def step(label, folder, commands, *, outputs, **kw):
            assert label == 'window' and sorted(outputs) == sorted(f'build/winwindow_{v}.png' for v in vblanks)
            for v in vblanks:       # as mjs_win.step: files come back from a good job only
                if rc == 0 and v in windows:
                    outputs[f'build/winwindow_{v}.png'].write_bytes(windows[v])
            return rc, log
        monkeypatch.setattr(ww.rr.win, 'step', step)
        program = tmp_path / 'build/pc/pc_game'
        program.unlink(missing_ok=True)
        if linux is not None:
            program.write_text(f"""#!{sys.executable}
import sys
for i, word in enumerate(sys.argv):
    data = {linux!r}.get(int(sys.argv[i + 1])) if word == '--dump-frame' else None
    if data is not None:
        open(sys.argv[i + 2], 'wb').write(data)
print({says!r}, file=sys.stderr)
sys.exit({code})
""")
            program.chmod(0o755)
        return ww.run_game(DIR, 1300, list(vblanks), {})
    return run


def rows(text):
    return [line.removeprefix('win_window: ').removesuffix(' (Windows window vs Linux headless dump)') for line in text.splitlines() if line.startswith('win_window: ')]


A, B = b'picture a', b'picture b'
BOTH = {300: A, 1200: B}


def test_both_pictures_the_same(both, capsys):
    assert both(BOTH, BOTH) == 0
    assert rows(capsys.readouterr().out) == ['vblank 300: IDENTICAL', 'vblank 1200: IDENTICAL']


def test_both_pictures_there_and_different(both, capsys):
    assert both(BOTH, {300: A, 1200: A}) == 1
    assert rows(capsys.readouterr().out) == ['vblank 300: IDENTICAL', 'vblank 1200: DIFFER']


@pytest.mark.parametrize('says,shown', [(FOREIGN, [FOREIGN]), (USAGE, [USAGE.splitlines()[0]]), ('', ['it printed no error']),
                                        ('\n'.join('frame %d' % i for i in range(9)), ['frame %d' % i for i in range(4, 9)])])
def test_a_linux_program_that_refuses(both, capsys, says, shown):
    """The live run of 12-29 19:01 (MJS 261229-190146-0ea7af): both Windows pictures there, the Linux program ended with 2. It said DIFFER."""
    assert both(BOTH, {}, code=2, says=says) == 1
    out = capsys.readouterr().out
    assert rows(out) == ['vblank 300: MISSING on Linux', 'vblank 1200: MISSING on Linux', 'the Linux run ended with exit 2:']
    assert [line[4:] for line in out.splitlines() if line.startswith('    ')] == shown


def test_no_linux_program(both, capsys):
    assert both(BOTH, None) == 1
    out = capsys.readouterr().out
    assert rows(out) == ['vblank 300: MISSING on Linux', 'vblank 1200: MISSING on Linux', 'the Linux run did not start:']
    assert '    build/pc/pc_game is missing (make pc)' in out


def test_one_picture_of_one_side(both, capsys):
    """A Linux run that ends well and leaves one out, or leaves an empty file; a Windows run that brings back one."""
    assert both(BOTH, {300: A, 1200: b''}) == 1
    assert rows(capsys.readouterr().out) == ['vblank 300: IDENTICAL', 'vblank 1200: MISSING on Linux', 'the Linux run ended with exit 0:']
    assert both({1200: B}, BOTH) == 1
    assert rows(capsys.readouterr().out) == ['vblank 300: MISSING on Windows', 'vblank 1200: IDENTICAL']


def test_a_failed_windows_run_shows_no_older_picture(both, capsys):
    assert both(BOTH, BOTH) == 0
    capsys.readouterr()
    assert both(BOTH, BOTH, rc=1) == 1
    assert rows(capsys.readouterr().out) == ['vblank 300: MISSING on Windows', 'vblank 1200: MISSING on Windows', 'the Windows run failed (exit 1)']
    assert both(BOTH, {}, rc=1, code=2) == 1        # the first live run, MJS 261229-185831-5cbd55
    assert rows(capsys.readouterr().out)[:2] == ['vblank 300: MISSING on Windows and Linux', 'vblank 1200: MISSING on Windows and Linux']


def test_the_older_linux_picture_is_gone_too(both, capsys):
    assert both(BOTH, BOTH) == 0
    assert both(BOTH, {}, code=2, says=FOREIGN) == 1
    assert 'vblank 300: MISSING on Linux' in rows(capsys.readouterr().out)


def test_a_linux_program_that_fails_behind_its_pictures(both, capsys):
    assert both(BOTH, BOTH, code=139, says='it crashed') == 1
    assert rows(capsys.readouterr().out) == ['vblank 300: IDENTICAL', 'vblank 1200: IDENTICAL', 'the Linux run ended with exit 139:']


@pytest.mark.parametrize('log', [[], STARTED[:1], STARTED[1:]])
def test_equal_pictures_without_the_driver_lines_fail(both, log):
    assert both(BOTH, BOTH, log=log) == 1


def test_the_pictures_lie_where_the_step_fetches_them(monkeypatch, tmp_path):
    monkeypatch.setattr(ww, 'OUT', tmp_path)
    monkeypatch.setattr(ww, 'ROOT', tmp_path)
    seen = []

    def step(name, folder, commands, *, outputs, **kw):
        seen.append((folder, commands, list(outputs)))
        return 0, STARTED

    monkeypatch.setattr(ww.rr.win, 'step', step)
    ww.run_game(DIR, 1300, [300, 1200], {})
    (folder, commands, outputs), = seen
    assert outputs == ['build/winwindow_300.png', 'build/winwindow_1200.png'] and astray(folder, commands, outputs) == []
    assert astray(folder, without_root(commands), outputs) == outputs       # the fault of 12-29: they would lie in bin/build/


@pytest.mark.parametrize('folder', [r'C:\MML1\mml-a b', r'C:\MML1\mml test'])
def test_a_folder_with_a_space_is_refused(folder, capsys):
    with pytest.raises(ww.rr.win.SetupError, match='use a task folder'):
        ww.main(['--no-build', '--dir', folder])


@pytest.mark.parametrize('dump', ['', ','])
def test_no_vblank_to_compare_is_refused(dump, capsys):
    with pytest.raises(SystemExit) as stopped:
        ww.main(['--no-build', '--dir', DIR, '--dump', dump])
    assert stopped.value.code == 2 and 'nothing would be compared' in capsys.readouterr().err
