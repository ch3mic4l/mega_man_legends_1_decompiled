"""tools/pc/win/player20_run.py: what it stages for the Windows step and how it judges the step's log (MJS faked)."""
from pathlib import Path
import re
import sys
import zipfile

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / 'tools/pc/win'))
import player20_run as p20

DIR = r'C:\MML1\mml-test'


@pytest.mark.parametrize('version,title', [('2.0', 'Mega Man Legends 2.0'), ('2.0-test5.2', 'Mega Man Legends 2.0 test build')])
@pytest.mark.parametrize('rc,log,want', [
    (0, ['player20: first start: exit 0: ok', 'player20: PASS (1 checks, 0 failed)'], 0),
    (1, ['player20: first start: exit 0: FAIL', 'player20: FAIL (1 checks, 1 failed)'], 1),
    (0, ['no verdict line'], 1),
])
def test_stages_synthetic_cards_and_reads_the_verdict(tmp_path, monkeypatch, rc, log, want, version, title):
    monkeypatch.setattr(p20.version20, 'load', lambda: (version, []))
    seen = []

    def step(label, wdir, lines, **kw):
        assert (label, wdir) == ('player20', DIR) and kw['home_only'] and lines[-1].endswith(r'-File bin\player20.ps1')
        assert f'set MML_EXPECTED_BUILD={title} {version}' in lines
        seen.append({name: Path(path) for name, path in kw['inputs'].items()})
        return rc, log

    monkeypatch.setattr(p20.rr, 'ROOT', tmp_path)
    monkeypatch.setattr(p20.rr.win, 'step', step)
    assert p20.main(['--dir', DIR]) == want
    legacy, other = (seen[0][f'cards/{name}.mcd'] for name in ('legacy', 'other'))
    stamp = legacy.stat().st_mtime_ns
    assert p20.main(['--dir', DIR]) == want and legacy.stat().st_mtime_ns == stamp      # the same files: the same job key
    for path, passes in ((legacy, 2700), (other, 5400)):
        data = path.read_bytes()
        assert len(data) == 131072 and data[0x8A:0x9D] == b'BASLUS-00603-DASH00'
        assert int.from_bytes(data[0x2180:0x2184], 'little') == passes and data[0x3F00:0x4000] == bytes(0x100)


def test_the_1_0_1_program_comes_from_its_archive(tmp_path, monkeypatch):
    archive = tmp_path / 'old.zip'
    with zipfile.ZipFile(archive, 'w') as z:
        z.writestr('mml-pc-1.0.1-windows-x86_64/Mega Man Legends.exe', b'MZ old')
        z.writestr('mml-pc-1.0.1-windows-x86_64/LICENSE', b'x')

    def step(label, wdir, lines, **kw):
        assert lines[-1].endswith(r'-File bin\player20.ps1 -Old10 bin\old10.exe')
        assert Path(kw['inputs']['bin/old10.exe']).read_bytes() == b'MZ old'
        return 0, ['player20: PASS (1 checks, 0 failed)']
    monkeypatch.setattr(p20.rr, 'ROOT', tmp_path)
    monkeypatch.setattr(p20.rr.win, 'step', step)
    assert p20.main(['--dir', DIR, '--old', str(archive)]) == 0
    assert p20.main(['--dir', DIR, '--old', str(tmp_path / 'none.zip')]) == 2


def test_without_a_disc_none_is_staged(tmp_path, monkeypatch):
    def step(label, wdir, lines, **kw):
        assert lines[-1].endswith(r'-File bin\player20.ps1 -NoDisc') and not kw['home_only']
        assert sorted(kw['inputs']) == ['bin/pc_game.exe', 'bin/player20.ps1', 'cards/legacy.mcd', 'cards/other.mcd']
        return 0, ['player20: PASS (1 checks, 0 failed)']
    monkeypatch.setattr(p20.rr, 'ROOT', tmp_path)
    monkeypatch.setattr(p20.rr.win, 'step', step)
    assert p20.main(['--dir', DIR, '--no-disc']) == 0
    with pytest.raises(SystemExit) as stop:
        p20.main(['--dir', DIR, '--no-disc', '--old', 'x.zip'])
    assert stop.value.code == 2


def test_a_folder_outside_the_task_area_is_refused(capsys):
    assert p20.main(['--dir', r'C:\Users\me']) == 2
    assert 'task folder' in capsys.readouterr().err


def test_the_script_never_opens_the_users_own_folders():
    text = (ROOT / 'tools/pc/win/player20.ps1').read_text(encoding='ascii')
    for name in ('XDG_CONFIG_HOME', 'XDG_DATA_HOME', 'HOME'):
        assert f'$env:{name} = ' in text
    assert 'APPDATA' not in text and 'USERPROFILE' not in text


def test_no_script_variable_hides_a_parameter():
    """PowerShell's names have no case: a `$old` card path once replaced the -Old program, and the 1.0.1 checks passed without it."""
    text = (ROOT / 'tools/pc/win/player20.ps1').read_text(encoding='ascii')
    head = re.search(r'^param\((.*?)\)$', text, re.M | re.S).group(1)
    params = {name.lower(): name for name in re.findall(r'\$(\w+)', head)}
    assert set(params.values()) == {'Exe', 'Disc', 'Card', 'Other', 'Old10', 'NoDisc'}
    code = '\n'.join(line.split('#')[0] for line in text.splitlines())
    assert [name for name in re.findall(r'\$(\w+)', code) if name != params.get(name.lower(), name)] == []
    play = text[text.index('function Play'):text.index('function Case')]
    assert play.index('$global:LASTEXITCODE = -1') < play.index('& $program')
