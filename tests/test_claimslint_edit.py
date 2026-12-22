"""Task-local claim edits preserve table boundaries and other lanes' claims."""
import importlib.util
import os
from pathlib import Path
import subprocess
import sys

import pytest

ROOT = Path(os.environ.get('SLCMD_ROOT', Path(__file__).resolve().parents[1]))
sys.path.insert(0, str(ROOT / 'tools'))
spec = importlib.util.spec_from_file_location('claimslint_edit_tool', ROOT / 'tools/claimslint.py')
claims = importlib.util.module_from_spec(spec)
spec.loader.exec_module(claims)
HEAD = '# Claims\n\n| lane | scope | state |\n|---|---|---|\n'
OTHER = '| lane4 | m7-demo r1: `other.py` | live |\n'
TAIL = '\n## Coordination\nKeep this text.\n'


def test_add_before_prose_and_extend_exact_task():
    original = HEAD + OTHER + TAIL
    added = claims.edit_claim(original, 'mml-m7-demo-r1', 'lane3', '`a.py`')
    assert added == HEAD + OTHER + '| lane3 | m7-demo r1: `a.py` | live |\n' + TAIL
    assert claims.check(added) == []
    assert claims.edit_claim(added, 'm7-demo r1', 'lane3', '`a.py`') == added
    extended = claims.edit_claim(added, 'm7-demo-r1', 'lane3', '`b.py`')
    assert 'm7-demo r1: `a.py`; `b.py` | live' in extended
    assert OTHER in extended and extended.endswith(TAIL)


def test_release_only_exact_lane_and_attempt():
    before = HEAD + OTHER + '| lane3 | m7-demo r1: a | live |\n| lane3 | m7-demo r2: b | live |\n' + TAIL
    after = claims.edit_claim(before, 'mml-m7-demo-r1', 'lane3', release=True)
    assert after == before.replace('| lane3 | m7-demo r1: a | live |', '| lane3 | m7-demo r1: a | released |')
    assert claims.edit_claim(after, 'mml-m7-demo-r1', 'lane3', release=True) == after
    assert after.count('| live |') == 2


@pytest.mark.parametrize('kwargs', [
    {'task': 'bad', 'lane': 'lane3', 'scope': 'a'},
    {'task': 'm7-demo-r1', 'lane': '', 'scope': 'a'},
    {'task': 'm7-demo-r1', 'lane': 'lane3', 'scope': 'a\nb'},
    {'task': 'm7-demo-r1', 'lane': 'lane3', 'scope': 'a | b'},
    {'task': 'm7-demo-r1', 'lane': 'lane3', 'scope': ''},
    {'task': 'm7-demo-r1', 'lane': 'lane3', 'release': True},
])
def test_bad_input_refused(kwargs):
    with pytest.raises(ValueError):
        claims.edit_claim(HEAD + OTHER + TAIL, **kwargs)


def test_bad_table_duplicate_and_closed_refused():
    for text in (HEAD + '\n' + OTHER,
                 HEAD + OTHER + OTHER,
                 HEAD + OTHER.replace('live', 'released')):
        with pytest.raises(ValueError):
            claims.edit_claim(text, 'm7-demo-r1', 'lane4', 'more')
    assert claims.check(claims.edit_claim(HEAD, 'm7-demo-r1', 'lane3', r'a \| b and `x | y`')) == []


def test_cli_edits_without_staging_or_releasing_other_lane(tmp_path):
    subprocess.run(['git', 'init', '-q', '-b', 'lane3', str(tmp_path)], check=True)
    file = tmp_path / 'claims.md'
    file.write_text(HEAD + OTHER + TAIL)
    def run(*args):
        return subprocess.run([sys.executable, str(ROOT / 'tools/claimslint.py'), *args, str(file)],
                              cwd=tmp_path, capture_output=True, text=True)
    result = run('--add', '`a.py`', '--task', 'mml-m7-demo-r1')
    assert result.returncode == 0, result.stderr
    assert 'not staged' in result.stdout
    assert subprocess.check_output(['git', 'diff', '--cached', '--name-only'], cwd=tmp_path) == b''
    assert run('--release', 'mml-m7-demo-r1').returncode == 0
    assert OTHER in file.read_text()
    before = file.read_bytes()
    assert run('--release', 'mml-m7-absent-r1').returncode == 2
    assert run('--add', 'x', '--task', 'mml-m7-demo-r1', '--staged').returncode == 2
    assert file.read_bytes() == before


@pytest.mark.parametrize('row_scope, new', [
    ('`src/ovl/st02/opening_flight_scene.c`', '`opening_flight_scene.c`'),
    ('text.c', 'xt.c'),
    ('foo.c (Func_a only)', 'foo.c'),
    ('`a.py`; foo.c (Func_a only)', 'foo.c'),
])
def test_add_extends_unless_an_item_matches_exactly(row_scope, new):
    """slcmd1 review P3 3: a substring of an item (or of the task key) is a new scope item."""
    row = f'| lane3 | m7-demo r1: {row_scope} | live |\n'
    extended = claims.edit_claim(HEAD + row + TAIL, 'mml-m7-demo-r1', 'lane3', new)
    assert f'm7-demo r1: {row_scope}; {new} | live' in extended
    assert claims.edit_claim(extended, 'mml-m7-demo-r1', 'lane3', new) == extended


def test_add_key_substring_is_new_scope():
    row = '| lane3 | m7-demo r1: `a.py` | live |\n'
    assert 'm7-demo r1: `a.py`; demo |' in claims.edit_claim(HEAD + row + TAIL, 'mml-m7-demo-r1', 'lane3', 'demo')


@pytest.mark.parametrize('state', ['released after the F228 correction', 'done', 'released 2026-12-07: 4 commits'])
def test_release_keeps_a_closed_row_unchanged(state):
    """slcmd1 review P3 4: releasing a row that is already not live is a no-op (annotation kept)."""
    before = HEAD + OTHER + f'| lane3 | m7-demo r1: a | {state} |\n' + TAIL
    assert claims.edit_claim(before, 'mml-m7-demo-r1', 'lane3', release=True) == before
