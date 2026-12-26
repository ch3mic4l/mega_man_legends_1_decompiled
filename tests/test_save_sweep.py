"""Regression cases from the charged sweep (261226-085400-0e16b0)."""
import pytest

import save_sweep as sweep


def test_empty(monkeypatch, capsys):
    tag = '31-15-29715-0'
    snapshot = ('15', 29715, '25.0.9', [], ['34'], 'yes')
    monkeypatch.setattr(sweep, 'load', lambda *args: [('1', 5100, '25.0.9', [], ['34'], 'yes')])
    result = sweep.probe(tag, None, None, snapshot)
    with pytest.raises(ValueError, match='unresolved'):
        sweep.finish([tag], [result])
    output = capsys.readouterr().out
    assert 'UNJUDGED 31-15-29715-0 25.0.9' in output
    assert 'LOADS 1 UNJUDGED 1' in output and 'COMPLETE' not in output
    print(output)


def test_cover(capsys):
    want = ['F23'] * 3 + ['F20'] * 4
    row = ('1', 7483, '6.2.0', want, ['620'], 'yes')
    hit = sweep.compare(want, [row])
    assert hit == 7483
    sweep.finish(['raid'], [('raid', '6.2.0', hit)])
    assert 'MATCHED 1' in capsys.readouterr().out
    miss = sweep.compare(want, [(*row[:3], want[1:], *row[4:])])
    assert miss is None
    with pytest.raises(ValueError, match='unresolved'):
        sweep.finish(['raid'], [('raid', '6.2.0', miss)])
    assert 'COMPLETE' not in capsys.readouterr().out


@pytest.mark.parametrize('tags', [[], ['a'], ['a', 'a'], ['b', 'a'], ['a', 'x']])
def test_incomplete(tags):
    with pytest.raises(ValueError, match='probe'):
        sweep.finish(['a', 'b'], [(tag, '0.1.0', 1) for tag in tags])


def test_unknown():
    with pytest.raises(ValueError, match='unresolved'):
        sweep.finish(['a'], [('a', '0.1.0', 'unknown')])


@pytest.mark.parametrize('bad', ['missing', 'wrong', 'skipped', 'early', 'empty'])
def test_road(bad):
    path = 'SW spawn 1 5000 10 0\nSW spawn 2 6200 17 0\nSW spawn 3 7700 16 0\nSW spawn 4 9600 6 0\n'
    hall = 'HALL 1A 10=1 19=0\n'
    sweep.check_road(path + hall)
    fault = {'missing': path, 'wrong': path + hall.replace('10=1', '10=0'),
             'skipped': path + hall.replace('19=0', '19=1'),
             'early': path.replace('17 0', '16 0') + hall, 'empty': hall}
    with pytest.raises(ValueError, match='City Hall') as exc:
        sweep.check_road(fault[bad])
    print(bad, exc.value)


@pytest.mark.parametrize('line', ['MISSION 1 50', 'MISSION 1 ? 6.0.1 / /yes',
                                  'MISSION 1 50 6.0.1 / /yes /extra',
                                  'MISSION 1 50 6.0.1 ?? / /yes',
                                  'MISSION 1 50 6.0.1 / /yes\nMISSION 1 49 6.0.1 / /yes'])
def test_truncated(line):
    with pytest.raises(ValueError):
        sweep.events(line)


def test_children(tmp_path, monkeypatch):
    import savesum_check
    from types import SimpleNamespace

    monkeypatch.setattr(sweep.rc.gr, 'disc_args', lambda *args: [])
    monkeypatch.setattr(sweep, 'carddir', tmp_path)
    monkeypatch.setattr(sweep, 'program', '/bin/false')
    slot = savesum_check.seal(bytes(0x1f00))
    args = (slot, bytes(131072), 'negative', 4217, ('1', 5140, '6.0.1'))
    with pytest.raises(AssertionError, match='negative') as exc:
        sweep.load(*args)
    print('Continue', exc.value)
    a = SimpleNamespace(program=sweep.program, cue=None, chd=None, cd_timing='cpu', timeout=30)
    with sweep.rc.gr.smoke.terminate_guard() as guard:
        out = sweep.rc.run_one(sweep.chain()[0], a, tmp_path, {
            sweep.chain()[0]['id']: tmp_path / 'card.mcd'}, guard)
    assert not out['pass'] and 'process exit 1' in out['detail'], out
    print('replay', out['detail'])
    monkeypatch.setattr(sweep, 'program', tmp_path / 'absent')
    with pytest.raises(FileNotFoundError):
        sweep.load(*args)
    with pytest.raises(AssertionError):
        sweep.load(slot[:-1], *args[1:])
    with pytest.raises(ValueError):
        sweep.load(slot[:0x194] + b'\x01' + slot[0x195:], *args[1:])

    def timeout(*args, **kwargs):
        raise sweep.subprocess.TimeoutExpired('pc_game', 180)

    monkeypatch.setattr(sweep.subprocess, 'run', timeout)
    with pytest.raises(sweep.subprocess.TimeoutExpired):
        sweep.load(*args)


@pytest.mark.parametrize('fault', ['end', 'placement', 'location', 'records'])
def test_partial(tmp_path, monkeypatch, fault):
    import savesum_check
    from subprocess import CompletedProcess

    monkeypatch.setattr(sweep.rc.gr, 'disc_args', lambda *args: [])
    monkeypatch.setattr(sweep, 'carddir', tmp_path)
    rows = {'placement': 'START world placed x', 'records': 'MISSION 1 5100 6.0.1 / /yes',
            'end': 'SW end 6900'}
    if fault == 'location':
        rows['records'] = 'MISSION 1 5100 6.1.1 / /yes'
    else:
        del rows[fault]
    proc = CompletedProcess([], 0, '\n'.join(rows.values()).encode())
    monkeypatch.setattr(sweep.subprocess, 'run', lambda *args, **kwargs: proc)
    with pytest.raises(AssertionError):
        sweep.load(savesum_check.seal(bytes(0x1f00)), bytes(131072), 'partial',
                   4217, ('1', 5140, '6.0.1'))
