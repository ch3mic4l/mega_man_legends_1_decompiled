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


# m7-landfarm1: the inputs that decide the choice, one each (contract matrix row (a)), and the states that must not pick a
# candidate (row (b)): an unwritable candidate, an `unknown` filesystem type (stat failed), a candidate that is a file.
@pytest.mark.skipif(os.geteuid() == 0, reason='root writes everywhere: -w cannot be false')
def test_unwritable_candidate_is_skipped(tmp_path):
    (tmp_path / 'ro').mkdir()
    (tmp_path / 'ro').chmod(0o555)
    try:
        assert pick(tmp_path, {'scratch': 'nfs', 'ro': 'xfs', 'good': 'xfs'}, 'ro', 'good', min_kb=1) == tmp_path / 'good'
    finally:
        (tmp_path / 'ro').chmod(0o755)


def test_unknown_candidate_type_is_skipped(tmp_path):
    assert pick(tmp_path, {'scratch': 'nfs', 'odd': 'unknown', 'good': 'xfs'}, 'odd', 'good', min_kb=1) == tmp_path / 'good'


def test_unknown_scratch_type_counts_as_network(tmp_path):
    assert pick(tmp_path, {'scratch': 'unknown', 'var': 'xfs'}, 'var', min_kb=1) == tmp_path / 'var'


def test_a_file_is_no_candidate(tmp_path):
    scratch = tmp_path / 'scratch'
    scratch.mkdir()
    (tmp_path / 'file').write_text('')
    env = dict(os.environ, MML_ENTRY_FSTYPES=f'{scratch}=nfs {tmp_path / "file"}=xfs', MML_ENTRY_LOCAL_MIN_KB='1')
    res = subprocess.run(['bash', str(ENTRY), '--workbase', str(scratch), str(tmp_path / 'file')], env=env,
                         capture_output=True, text=True, check=True)
    assert res.stdout.strip() == str(scratch)


def test_the_room_threshold_alone_decides(tmp_path):
    types = {'scratch': 'nfs', 'var': 'xfs'}
    assert pick(tmp_path, types, 'var', min_kb=1) == tmp_path / 'var'
    assert pick(tmp_path, types, 'var', min_kb=10**15) == tmp_path / 'scratch'


def test_candidate_order_decides(tmp_path):
    types = {'scratch': 'nfs', 'a': 'xfs', 'b': 'xfs'}
    assert pick(tmp_path, types, 'a', 'b', min_kb=1) == tmp_path / 'a'
    assert pick(tmp_path, types, 'b', 'a', min_kb=1) == tmp_path / 'b'


def test_workbase_through_stdin_with_the_entryhang_preamble(tmp_path):
    """The portable entries run `bash -s -- --workbase` on entry.sh read from source.tar: the m7-entryhang1 preamble (its
    functions, the --selftest-run branch) must leave that mode as it was: one directory on stdout, rc 0, no trap output."""
    scratch = tmp_path / 'scratch'
    scratch.mkdir()
    (tmp_path / 'var').mkdir()
    env = dict(os.environ, MML_ENTRY_FSTYPES=f'{scratch}=nfs {tmp_path / "var"}=xfs', MML_ENTRY_LOCAL_MIN_KB='1')
    res = subprocess.run(['bash', '-s', '--', '--workbase', str(scratch), str(tmp_path / 'var')], input=ENTRY.read_text(),
                         env=env, capture_output=True, text=True, timeout=30)
    assert res.returncode == 0
    assert res.stdout == f'{tmp_path / "var"}\n'
    assert 'mjs-entry' not in res.stderr


def test_the_work_tree_is_chosen_before_the_exit_trap_and_the_command_runs_in_its_own_session():
    """Both rule sets on the real path: the local work folder line comes before the EXIT trap is set (so on_exit's cleanup
    removes that folder, bounded), and the command runs through run_command (own session, token) after it."""
    text = ENTRY.read_text()
    real = text.split('rev=$1; shift', 1)[1]
    i_base = real.index('base=$(workbase "$scratch" /var/tmp)')
    i_line = real.index('work tree in local $work')
    i_trap = real.index("trap 'on_exit \"$?\"' EXIT")
    i_run = real.index('run_command "$work/t/cmd.pid" "$@"')
    i_exit = real.index('echo "mjs-entry: exit=$rc')
    assert i_base < i_line < i_trap < i_run < i_exit
    assert 'nice -n 19 "$@" || rc=$?' not in real   # the farmtail1 bare command line is gone: only run_command
