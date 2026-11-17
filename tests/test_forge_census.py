"""tools/pc/forge_census.py: the forge census's loader listing (m7-pcplay56)."""
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'tools' / 'pc'))
import forge_census as fc  # noqa: E402


def manifest(*rows):
    return [dict(id=i, start=s, card=c) for i, s, c in rows]


A = manifest(('root', 'new_game', {'files': 1, 'generate': True, 'set_flags': [5]}),
             ('kid', 'root', {'files': 1, 'generate': True}),
             ('grandkid', 'kid', {'files': 1, 'generate': True, 'stage': 3}),
             ('lonely', 'new_game', {'files': 1, 'generate': True, 'chapter': 2}),
             ('plain', 'new_game', {'files': 1, 'generate': True}))
B = manifest(('root', 'new_game', {'files': 1, 'generate': True, 'set_flags': [5]}),
             ('other', 'root', {'files': 1, 'generate': True}))


def test_loaders_direct_and_descendants():
    tree = fc.loaders(A)
    assert tree['root'] == (['kid'], ['kid', 'grandkid'])
    assert tree['kid'] == (['grandkid'], ['grandkid'])
    assert tree['lonely'] == ([], [])


def test_census_lists_only_forging_entries_per_branch():
    rows = dict(fc.census([('x', A), ('y', B)]))
    assert set(rows) == {'root', 'grandkid', 'lonely'}
    assert [(n, d, desc) for n, _, d, desc in rows['root']] == [('x', ['kid'], ['kid', 'grandkid']), ('y', ['other'], ['other'])]
    assert [n for n, *_ in rows['lonely']] == ['x']


def test_markdown_names_loaders_absent_branches_and_no_loaders():
    text = fc.markdown([('x', A), ('y', B)], [('x', 'r1'), ('y', 'r2')])
    assert 'Revisions: x `r1`, y `r2`.' in text
    assert '3 entries forge' in text
    assert '- **x**: 1/2; direct `kid`.\n  Descendants: `grandkid`.' in text
    assert '- **y**: 1/1; direct `other`.' in text
    assert '- **x**: no loaders (0/0).' in text
    assert '- absent on y.' in text
    assert 'Forges: chapter 2.' in text


C = [dict(id='a', start='new_game', card={'files': 1, 'generate': True, 'at': 100},
          checks=[{'pass': 90, 'facts': {'hp': 30}}, {'pass': 120, 'facts': {'hp': 5}}]),
     dict(id='b', start='a', card={'files': 1, 'generate': True, 'at': 50, 'chain': 'copy', 'set_flags': [1540]},
          checks=[{'pass': 40, 'facts': {'hp': 96, 'hp_max': 96}}]),
     dict(id='c', start='b', card={'files': 1, 'generate': True, 'at': 70, 'chain': 'copy'},
          checks=[{'pass': 60, 'facts': {'hp': 36}}]),
     dict(id='side', start='b'),
     dict(id='loop1', start='loop2'), dict(id='loop2', start='loop1')]


def test_chain_walks_start_links_from_new_game():
    assert [e['id'] for e in fc.chain(C, 'c')] == ['a', 'b', 'c']
    assert [e['id'] for e in fc.chain(C, 'loop1')] == ['loop2', 'loop1']


def test_chain_rows_life_before_the_save_and_inherited_max():
    rows = fc.chain_rows(C, 'c', life_max=80)
    assert [(d, i, f) for d, i, f, _, _ in rows] == [(1, 'a', {}), (2, 'b', {'set_flags': [1540]}), (3, 'c', {})]
    assert rows[0][3:] == ((100, None), (90, 30, 80))          # the check after the save is not read
    assert rows[2][3:] == ((70, 'copy'), (60, 36, 96))         # hp_max carried from b
    assert fc.chain_rows(C, 'a')[0][4] == (90, 30, None)


def test_chain_markdown_rows_and_count():
    text = fc.chain_markdown(C, 'c', life_max=80)
    assert '| 1 | `a` | none | save at pass 100 | 30 (pass 90) -> 80 (+50) |' in text
    assert '| 2 | `b` | set_flags [1540] | save at pass 50, `chain: copy` | 96 (pass 40) -> 96 (+0) |' in text
    assert '3 entries; 1 forge: `b`.' in text
    assert 'life_max not checked' in fc.chain_markdown(C, 'a')
