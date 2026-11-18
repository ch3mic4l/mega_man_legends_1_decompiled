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


BEGIN_LINE = GEN.split('\n', 1)[0] + '\n'


@pytest.mark.parametrize('body', [
    # m7-chaintable1 review: the generated block on one side, the old hand table on the other; diff3 with a base
    conflict(GEN, OLD),
    conflict(GEN, OLD, base=OLD.replace('hand-edited', 'base')),
    # the begin marker auto-merged, the end marker inside a conflict; duplicate markers with a second conflict in the block
    BEGIN_LINE + conflict(GEN.split('\n', 1)[1], OLD),
    GEN.replace('| 2 |', conflict('| 2 | ours |\n', '| 2 | theirs |\n') + '| 2 |', 1).replace(ct.END + '\n', '')
    + conflict(ct.END + '\n', ct.END + '\n\n'),
    # text beside a marker, a marker before the span, an unterminated conflict
    conflict('prose A\n' + GEN, OLD),
    conflict(GEN + 'prose B\n', OLD),
    ct.END + '\n' + conflict(GEN, OLD),
    '<<<<<<< HEAD\n' + GEN,
    # m7-chaintable1fix review: a markerless side with revised prose; a second complete copy after merged prose
    conflict(GEN, OLD + '\nRevised prose after the old table.\n'),
    conflict(GEN, OLD) + '\nMerged prose between the copies.\n\n' + GEN,
    # orphan delimiters, a hunk without its separator, a base after the separator
    '>>>>>>> theirs\n' + GEN,
    GEN + '||||||| base\n',
    '<<<<<<< HEAD\n' + GEN + '>>>>>>> lane\n',
    '<<<<<<< HEAD\n' + GEN + '=======\n' + OLD + '||||||| base\n' + OLD + '>>>>>>> lane\n',
    # m7-chaintable1fix2 review P2 #1: ours the whole block, theirs a begin marker, a row, then revised prose (no end marker)
    conflict(GEN, BEGIN_LINE + '| 1 | theirs row |\nRevised prose beside the half block.\n'),
    # P2 #2: revised prose straight after the legacy Totals line (no blank line between)
    conflict(GEN, OLD + 'Revised prose straight after the totals.\n'),
    # P2 #3: a diff3 hunk with the begin marker on both sides and prose in its base, then a two-way hunk with the end marker
    conflict(BEGIN_LINE + '| 1 | ours |\n', BEGIN_LINE + '| 1 | theirs |\n', base='Base prose kept only in the base.\n')
    + '| 2 |\n' + conflict(ct.END + '\n', ct.END + '\n\n'),
    # a conflict wholly outside a correct block
    GEN + conflict('a\n', 'b\n'),
    # m7-chaintable1fix3 review P3: a lone separator, no opener before it (separator recognition on its own)
    GEN + '=======\n',
])
def test_any_conflict_delimiter_is_refused(tmp_path, capsys, body):
    """m7-chaintable1fix3: no recovery. --write exits 2 and leaves the README byte-identical, --check exits 1; both print the recipe."""
    text = 'head\n\n' + body + '\ntail\n'
    readme, args = run(tmp_path, text)
    assert ct.main(args + ['--check']) == 1
    out = capsys.readouterr().out
    assert 'DRIFT' in out and 'git checkout --ours' in out and ' ok' not in out
    assert ct.main(args + ['--write']) == 2
    err = capsys.readouterr().err
    assert 'merge conflict delimiter at line' in err and 'git checkout --ours' in err and '--write' in err
    assert readme.read_text() == text


def test_a_delimiter_lookalike_is_no_conflict(tmp_path):
    """Only lines git writes count: an `=======` with trailing text or a longer run of `<` is plain text."""
    readme, args = run(tmp_path, 'head\n======= not a delimiter\n<<<<<<<< eight\n' + GEN + 'tail\n')
    assert ct.main(args + ['--check']) == 0 and ct.main(args + ['--write']) == 0


def test_a_chain_that_does_not_reach_new_game_is_an_error(tmp_path):
    missing = [dict(id='t', start='missing', checks=[{'pass': 5, 'facts': {'stage': 1, 'chapter': 0}}])]
    with pytest.raises(ct.SetupError, match="'t' starts from 'missing', which is not in the manifest"):
        ct.block(missing, 't', 80, {})
    cycle = [entry('p', 'q', at=10, hp=80), entry('q', 'p', at=20, hp=80), dict(id='t', start='q')]
    with pytest.raises(ct.SetupError, match=r"a cycle at 'q' \(q -> p -> q\)"):
        ct.block(cycle, 't', 80, {})
    _, args = run(tmp_path, f'{ct.BEGIN}\n{ct.END}\n', chain=missing, owners={})
    assert ct.main(args + ['--check']) == 2 and ct.main(args + ['--write']) == 2


def test_a_readme_conflict_is_reported_before_broken_table_inputs(tmp_path, capsys):
    """m7-chaintable1fix3 review P2: a lone opener in the README and a milestone whose parent is missing. The README scan runs
    first in both modes: --check exits 1 and --write 2 with the recipe, not the chain error, and the README stays byte-identical."""
    missing = [dict(id='t', start='missing', checks=[{'pass': 5, 'facts': {'stage': 1, 'chapter': 0}}])]
    text = f'head\n<<<<<<< HEAD\n{ct.BEGIN}\n{ct.END}\ntail\n'
    readme, args = run(tmp_path, text, chain=missing, owners={})
    assert ct.main(args + ['--check']) == 1
    cap = capsys.readouterr()
    assert 'merge conflict delimiter at line 2' in cap.out and 'git checkout --ours' in cap.out and 'missing' not in cap.err
    assert ct.main(args + ['--write']) == 2
    cap = capsys.readouterr()
    assert 'merge conflict delimiter at line 2' in cap.err and 'git checkout --ours' in cap.err and 'starts from' not in cap.err
    assert readme.read_text() == text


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
