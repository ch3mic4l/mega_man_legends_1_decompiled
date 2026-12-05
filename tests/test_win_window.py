"""Desktop jobs own the game and stop only their own launcher child."""
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'tools/pc/win'))
import win_window as ww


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
