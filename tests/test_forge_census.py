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
