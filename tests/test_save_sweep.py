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
    assert 'COMPLETE 1' in capsys.readouterr().out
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
