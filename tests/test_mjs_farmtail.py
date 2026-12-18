"""m7-farmtail1: the game entry builds on a local filesystem when MJS's scratch is NFS (farm nodes)."""
import os
import subprocess
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]
ENTRY = ROOT / 'tools/mjs/game/entry.sh'


def pick(tmp_path, types, *candidates, min_kb=None):
    scratch = tmp_path / 'scratch'
    scratch.mkdir(exist_ok=True)
    env = dict(os.environ, MML_ENTRY_FSTYPES=' '.join(f'{tmp_path / k}={v}' for k, v in types.items()))
    if min_kb is not None:
        env['MML_ENTRY_LOCAL_MIN_KB'] = str(min_kb)
    for c in candidates:
        (tmp_path / c).mkdir(exist_ok=True)
    res = subprocess.run(['bash', str(ENTRY), '--workbase', str(scratch), *(str(tmp_path / c) for c in candidates)],
                         env=env, capture_output=True, text=True, check=True)
    return Path(res.stdout.strip())


def test_local_scratch_stays_home_behaviour(tmp_path):
    assert pick(tmp_path, {'scratch': 'ext2/ext3', 'var': 'overlayfs'}, 'var', min_kb=1) == tmp_path / 'scratch'


@pytest.mark.parametrize('fs', ['nfs', 'nfs4', 'cifs', 'fuse.sshfs'])
def test_network_scratch_moves_to_a_local_candidate(tmp_path, fs):
    assert pick(tmp_path, {'scratch': fs, 'var': 'overlayfs'}, 'var', min_kb=1) == tmp_path / 'var'


@pytest.mark.parametrize('fs', ['nfs', 'tmpfs'])
def test_network_or_memory_candidate_is_skipped(tmp_path, fs):
    got = pick(tmp_path, {'scratch': 'nfs', 'bad': fs, 'good': 'xfs'}, 'bad', 'good', min_kb=1)
    assert got == tmp_path / 'good'


def test_no_room_falls_back_to_scratch(tmp_path):
    assert pick(tmp_path, {'scratch': 'nfs', 'var': 'overlayfs'}, 'var', min_kb=10**15) == tmp_path / 'scratch'


def test_missing_candidate_falls_back_to_scratch(tmp_path):
    scratch = tmp_path / 'scratch'
    scratch.mkdir()
    env = dict(os.environ, MML_ENTRY_FSTYPES=f'{scratch}=nfs')
    res = subprocess.run(['bash', str(ENTRY), '--workbase', str(scratch), str(tmp_path / 'nope')], env=env,
                         capture_output=True, text=True, check=True)
    assert res.stdout.strip() == str(scratch)


def test_entry_builds_in_the_chosen_work_tree_and_removes_it():
    text = ENTRY.read_text()
    assert subprocess.run(['bash', '-n', str(ENTRY)]).returncode == 0
    assert 'base=$(workbase "$scratch" /var/tmp)' in text
    assert 'work=$(mktemp -d "$base/mml-entry.XXXXXX")' in text
    for line in ('git clone --no-checkout file:///mjs/repos/mml.git "$work/repo"', 'cd "$work/repo"',
                 'cp -R "$extract_dir" "$work/extract"', 'export TMPDIR="$work/t"'):
        assert line in text
    # The checkout, extract copy, temp and cache never go to the (NFS) scratch once a local work tree is chosen.
    for old in ('"$scratch/repo"', '"$scratch/extract"', '"$scratch/t"', '"$scratch/cache"'):
        assert old not in text
    cleanup = text.split('cleanup() {', 1)[1].split('\n}', 1)[0]
    # m7-entryhang1: the removal is bounded (bounded_rm); a scratch work tree keeps the scratch folder itself.
    assert 'bounded_rm "$work/repo" "$work/extract" "$work/t" "$work/cache"' in cleanup
    assert 'bounded_rm "$work"' in cleanup
    assert "trap 'on_exit \"$?\"' EXIT" in text
    on_exit = text.split('on_exit() {', 1)[1].split('\n}', 1)[0]
    assert 'phase cleanup\n' in on_exit and '    reap\n    cleanup\n    phase cleaned\n    exit "$rc"' in on_exit
