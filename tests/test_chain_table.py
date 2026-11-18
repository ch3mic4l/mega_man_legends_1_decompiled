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
    assert 'Totals: 4 links (3 cards + 1 card-less leg); **1 forge (1 of them overrides)**; **2 joins below life_max** (rows 1, 3)' in flat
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


def run(tmp_path, readme_text, chain=CHAIN, owners=None):
    man, cfg, readme = tmp_path / 'm.yaml', tmp_path / 'c.yaml', tmp_path / 'R.md'
    man.write_text(yaml.safe_dump({'milestones': chain}))
    cfg.write_text(yaml.safe_dump({'tip': chain[-1]['id'], 'life_max': 80,
                                   'owners': {'a': 'x', 'c': 'z'} if owners is None else owners}))
    readme.write_text(readme_text)
    return readme, ['--readme', str(readme), '--manifest', str(man), '--config', str(cfg)]


GEN = ct.block(CHAIN, 'end', 80, {'a': 'x', 'c': 'z'})
OLD = '| # | Entry |\n| --- | --- |\n| 1 | `a` hand-edited |\n\nTotals: hand-kept.\n'


def conflict(ours, theirs, base=None):
    return '<<<<<<< HEAD\n' + ours + (f'||||||| base\n{base}' if base is not None else '') + '=======\n' + theirs + '>>>>>>> lane\n'


@pytest.mark.parametrize('body', [
    # the review's probe: the generated block on one side, the old hand table on the other
    conflict(GEN, OLD),
    # diff3 style, with the base
    conflict(GEN, OLD, base=OLD.replace('hand-edited', 'base')),
    # the begin marker auto-merged, the end marker inside a conflict (a conflict that crosses a marker)
    GEN.split('\n', 1)[0] + '\n' + conflict(GEN.split('\n', 1)[1], OLD),
    # both sides carry the markers (duplicates), and a second conflict inside the block
    GEN.replace('| 2 |', conflict('| 2 | ours |\n', '| 2 | theirs |\n') + '| 2 |', 1).replace(ct.END + '\n', '')
    + conflict(ct.END + '\n', ct.END + '\n\n'),
])
def test_write_recovers_a_merge_conflict_in_or_across_the_block(tmp_path, body):
    readme, args = run(tmp_path, 'head\n\n' + body + '\ntail\n')
    assert ct.main(args + ['--check']) == 1                     # an unresolved conflict is never ok
    assert ct.main(args + ['--write']) == 0
    out = readme.read_text()
    assert ct.main(args + ['--check']) == 0
    assert out.count(ct.BEGIN) == 1 and out.count(ct.END) == 1
    assert not any(l.startswith(('<<<<<<<', '=======', '>>>>>>>', '|||||||')) for l in out.splitlines())
    assert out.startswith('head\n\n' + ct.BEGIN) and out.rstrip().endswith('tail')
    assert 'hand-edited' not in out and 'ours' not in out and 'theirs' not in out


@pytest.mark.parametrize('body, msg', [
    (conflict('prose A\n' + GEN, OLD), 'text before the begin marker'),
    (conflict(GEN + 'prose B\n', OLD), 'text after the end marker'),
    (ct.END + '\n' + conflict(GEN, OLD), 'end marker.*before the first begin|marker outside'),
    ('<<<<<<< HEAD\n' + GEN, 'unterminated'),
    # m7-chaintable1fix2 P2, the review's first probe: the block on one side, the old table and revised prose (no markers) on the other
    (conflict(GEN, OLD + '\nRevised prose after the old table.\n'), 'in a side with no block marker.*Revised prose'),
    # P2, the second probe: a block in a conflict, cleanly merged prose, then a second complete copy
    (conflict(GEN, OLD) + '\nMerged prose between the copies.\n\n' + GEN, 'a second copy of the block'),
    # P3: an orphan closing delimiter, and an orphan diff3 base delimiter, outside the block (a partial manual resolution)
    ('>>>>>>> theirs\n' + GEN, "orphan conflict delimiter '>>>>>>>'"),
    (GEN + '||||||| base\n', "orphan conflict delimiter '|||||||'"),
    # P3: a hunk missing its separator, and one with a base after the separator
    ('<<<<<<< HEAD\n' + GEN + '>>>>>>> lane\n', "bad conflict delimiter sequence.*'>>>>>>>' after '<<<<<<<'"),
    ('<<<<<<< HEAD\n' + GEN + '=======\n' + OLD + '||||||| base\n' + OLD + '>>>>>>> lane\n',
     "bad conflict delimiter sequence.*'\\|\\|\\|\\|\\|\\|\\|' after '======='"),
])
def test_write_refuses_a_conflict_it_cannot_place(tmp_path, capsys, body, msg):
    text = 'head\n' + body + 'tail\n'
    readme, args = run(tmp_path, text)
    assert ct.main(args + ['--check']) == 1                     # any delimiter is drift, never ok
    assert ct.main(args + ['--write']) == 2
    assert readme.read_text() == text                           # never a silent rewrite
    assert __import__('re').search(msg, capsys.readouterr().err)


def test_check_rejects_an_orphan_closing_delimiter_above_a_correct_block(tmp_path, capsys):
    """The review's P3 shape: a correct block with a leftover `>>>>>>> theirs` above it is drift, not ok."""
    readme, args = run(tmp_path, 'head\n>>>>>>> theirs\n' + GEN + 'tail\n')
    assert ct.main(args + ['--check']) == 1
    assert 'ok' not in capsys.readouterr().out


def test_check_rejects_a_conflict_outside_the_block(tmp_path):
    readme, args = run(tmp_path, 'head\n' + GEN + conflict('a\n', 'b\n') + 'tail\n')
    assert ct.main(args + ['--check']) == 1
    assert ct.main(args + ['--write']) == 0
    assert '<<<<<<< HEAD' in readme.read_text()                 # left for the user


def test_a_chain_that_does_not_reach_new_game_is_an_error(tmp_path):
    missing = [dict(id='t', start='missing', checks=[{'pass': 5, 'facts': {'stage': 1, 'chapter': 0}}])]
    with pytest.raises(ct.SetupError, match="'t' starts from 'missing', which is not in the manifest"):
        ct.block(missing, 't', 80, {})
    cycle = [entry('p', 'q', at=10, hp=80), entry('q', 'p', at=20, hp=80), dict(id='t', start='q')]
    with pytest.raises(ct.SetupError, match=r"a cycle at 'q' \(q -> p -> q\)"):
        ct.block(cycle, 't', 80, {})
    _, args = run(tmp_path, f'{ct.BEGIN}\n{ct.END}\n', chain=missing, owners={})
    assert ct.main(args + ['--check']) == 2 and ct.main(args + ['--write']) == 2


def test_forge_total_is_the_census_count():
    """An entry whose card only sets `stage` is one forge (forge_census.py --chain counts it), and one override of them."""
    import forge_census as fc
    chain = CHAIN[:2] + [entry('c', 'b', at=300, hp=80, check=296, stage=3), entry('d', 'c', at=400, hp=80, chapter=2),
                         dict(id='end', start='d')]
    rows = fc.chain_rows(chain, 'end', 80)
    census = sum(1 for _, _, f, _, _ in rows if f)
    flat = ' '.join(ct.block(chain, 'end', 80, {'a': 'x'}).split())
    assert census == 2 and '**2 forges (1 of them overrides)**' in flat
    assert f'{len(rows)} entries; {census} forge: `c`, `d`.' in fc.chain_markdown(chain, 'end', 80)


def test_a_card_without_a_life_check_is_an_unknown_join():
    chain = CHAIN[:2] + [entry('u', 'b', at=300), dict(id='end', start='u')]   # a generated save at pass 300, no hp check
    with pytest.raises(ct.SetupError, match=r'u: unknown join \(life at the save not checked\) with no owner'):
        ct.block(chain, 'end', 80, {'a': 'x'})
    text = ct.block(chain, 'end', 80, {'a': 'x', 'u': 'lane9 y'})
    assert '| 3 | `u` | `b` | 300 | unknown: no hp check at or before the save | unknown | none | lane9 y |' in text
    flat = ' '.join(text.split())
    assert '**1 joins below life_max** (rows 1)' in flat
    assert '**1 unknown join** (rows 3), a card whose life at the save is not checked' in flat
    assert 'Owners: x (rows 1); lane9 y (rows 3).' in flat
