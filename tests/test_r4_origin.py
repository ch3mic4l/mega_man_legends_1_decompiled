"""Invented observer records; no game data."""
from pathlib import Path
import sys
import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / 'tools/pc'))
import r4_origin as origin


def capture(reload=False):
    tags = ['before-save', 'after-save', 'after-load' if reload else 'control']
    return '\n'.join([
        f'origin: tag={tag} frame=14580 voice={v} cached=7 age=4 owner=1 phase=2 mixenv=9 on=1 stop=0 cycle=100'
        for tag in tags for v in (6, 8)
    ] + [f'origin-read: frame={f} voice={v} env=7 cycle={f}'
         for f in (14579, 14581) for v in (6, 8)])


@pytest.mark.parametrize('reload', [False, True])
def test_complete(reload):
    assert 'PASS' in origin.validate(capture(reload), reload)


@pytest.mark.parametrize('needle', ['tag=before-save', 'tag=after-save', 'tag=control',
                                    'frame=14579 voice=6', 'frame=14581 voice=8'])
def test_incomplete(needle):
    text = '\n'.join(x for x in capture().splitlines() if needle not in x)
    with pytest.raises(ValueError):
        origin.validate(text, False)


def test_duplicate():
    text = capture() + '\n' + capture().splitlines()[0]
    with pytest.raises(ValueError):
        origin.validate(text, False)


def test_reload_required():
    with pytest.raises(ValueError):
        origin.validate(capture(), True)


def test_observer_error():
    with pytest.raises(ValueError):
        origin.validate(capture() + '\norigin: FAIL synthetic', False)


def test_instrument_and_anchor_refusal():
    anchor = 'P.on_entry, P.on_return, P.w, P.note_error, P.guarded, P.phase_key ='
    out = origin.instrument(anchor, Path('/invented/observer.lua'))
    assert out.startswith(anchor)
    assert 'dofile([[/invented/observer.lua]])(SMOKE, P, guarded)' in out
    for source in ('', anchor + anchor):
        with pytest.raises(ValueError):
            origin.instrument(source, Path('/invented/observer.lua'))
    with pytest.raises(ValueError):
        origin.instrument(anchor, Path('/invented/]]/observer.lua'))


@pytest.mark.parametrize('failure', [False, True])
def test_private_runner_restores_globals(tmp_path, monkeypatch, failure):
    anchor = 'P.on_entry, P.on_return, P.w, P.note_error, P.guarded, P.phase_key ='
    probe = tmp_path / 'original.lua'
    probe.write_text(anchor)
    monkeypatch.setattr(origin.libsnd, 'ROOT', tmp_path)
    monkeypatch.setattr(origin.libsnd, 'PROBE', probe)
    monkeypatch.setattr(origin.libsnd, 'under_build', lambda p, _: p)
    monkeypatch.setattr(origin.libsnd, 'checked_destination', lambda p, _: p)
    monkeypatch.setenv('MML_R4_ORIGIN_RELOAD', 'prior')
    monkeypatch.delenv('MML_R4_ORIGIN_STATE', raising=False)
    import os
    def run(args):
        assert origin.libsnd.PROBE != probe
        assert 'dofile' in origin.libsnd.PROBE.read_text()
        assert os.environ['MML_R4_ORIGIN_RELOAD'] == '0'
        if failure:
            raise RuntimeError('invented setup failure')
        out = tmp_path / 'build/live'
        (out / 'redux.log').write_text(capture())
        return 0
    monkeypatch.setattr(origin.libsnd, 'main', run)
    if failure:
        with pytest.raises(RuntimeError):
            origin.main(['--out', 'build/live', '--', '--until-pass', '17'])
    else:
        assert origin.main(['--out', 'build/live', '--', '--until-pass', '17']) == 0
    assert origin.libsnd.PROBE == probe
    assert probe.read_text() == anchor
    assert os.environ['MML_R4_ORIGIN_RELOAD'] == 'prior'
    assert 'MML_R4_ORIGIN_STATE' not in os.environ
    assert not list((tmp_path / 'build/live').glob('observer-*'))


def test_redux_trailing_whitespace():
    text = "\n".join(line + " \t" for line in capture().splitlines())
    assert 'PASS' in origin.validate(text, False)
