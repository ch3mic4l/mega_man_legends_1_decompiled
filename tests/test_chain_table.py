"""tools/pc/chain_table.py: the release-chain table generated from the manifest (m7-chaintable1)."""
import sys
from pathlib import Path

import pytest
import yaml

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'tools' / 'pc'))
import chain_table as ct  # noqa: E402


def entry(i, start, at=None, hp=None, hp_max=None, check=None, **card):
    e = dict(id=i, start=start)
    if at is not None:
        e['card'] = dict(files=1, generate=True, at=at, **card)
    if hp is not None:
        f = dict(hp=hp)
        if hp_max is not None:
            f['hp_max'] = hp_max
        e['checks'] = [{'pass': check if check is not None else (at or 100) - 2, 'facts': f}]
    return e


CHAIN = [entry('a', 'new_game', at=100, hp=30, check=98),
         entry('b', 'a', at=200, hp=80, check=198),
         entry('c', 'b', at=300, hp=50, hp_max=96, check=296, stage=3),
         dict(id='end', start='c', checks=[{'pass': 900, 'facts': {'stage': 1, 'chapter': 0, 'hp': 80}}])]


def test_block_rows_totals_and_owners():
    text = ct.block(CHAIN, 'end', 80, {'a': 'lane3 x', 'c': 'lane6 y'})
    assert '| 1 | `a` | `new_game` | 100 | 30 / 80 (check at 98) | yes, +50 | none | lane3 x |' in text
    assert '| 2 | `b` | `a` | 200 | 80 / 80 (check at 198) | no | none | - |' in text
    assert '| 3 | `c` | `b` | 300 | 50 / 96 (check at 296) | yes, +46 | stage 3 | lane6 y |' in text
    assert '| 4 | `end` | `c` | - | no card: ends at the title (stage 1, chapter 0 at the last check, pass 900) | - | none | - |' in text
    flat = ' '.join(text.split())
    assert 'Totals: 4 links (3 cards + 1 card-less leg); **0 forges, 1 overrides**; **2 joins below life_max** (rows 1, 3)' in flat
    assert 'Owners: lane3 x (rows 1); lane6 y (rows 3).' in flat
    assert text.startswith(ct.BEGIN) and text.rstrip().endswith(ct.END)


def test_stale_and_missing_owners_are_errors():
    with pytest.raises(ct.SetupError, match='b: owner given but not an open join'):
        ct.block(CHAIN, 'end', 80, {'a': 'x', 'b': 'y', 'c': 'z'})
    with pytest.raises(ct.SetupError, match=r'c: open join \(\+46\) with no owner'):
        ct.block(CHAIN, 'end', 80, {'a': 'x'})


def test_check_and_write_round_trip(tmp_path):
    man, cfg, readme = tmp_path / 'm.yaml', tmp_path / 'c.yaml', tmp_path / 'R.md'
    man.write_text(yaml.safe_dump({'milestones': CHAIN}))
    cfg.write_text(yaml.safe_dump({'tip': 'end', 'life_max': 80, 'owners': {'a': 'x', 'c': 'z'}}))
    readme.write_text(f'head\n{ct.BEGIN}\nold row\n{ct.END}\ntail\n')
    args = ['--readme', str(readme), '--manifest', str(man), '--config', str(cfg)]
    assert ct.main(args + ['--check']) == 1
    assert ct.main(args + ['--write']) == 0
    assert ct.main(args + ['--check']) == 0
    out = readme.read_text()
    assert out.startswith('head\n') and out.endswith(f'{ct.END}\ntail\n') and 'old row' not in out
    readme.write_text('no markers\n')
    assert ct.main(args + ['--check']) == 2


def test_committed_readme_matches_the_manifest():
    """The drift test: the committed table is the one the manifest and the owners file generate."""
    assert ct.main(['--check']) == 0
