"""tools/orch/gate.sh and tools/orch/mergetip.sh hold one revision for the whole run (m7-retrolint3, retro 2026-11-17 proposal 3: immutable
revision inputs), and the gate/merge bring `expected/` up to date (gate128). The scripts run from a copy in a temporary git repo with stub
build commands (python, ninja, make, gate_pytest.sh), so nothing here builds or touches this tree."""
import os
import shutil
import subprocess
from pathlib import Path

import pytest

from orch_mjs import install

ROOT = Path(__file__).resolve().parents[1]
GIT_ENV = {"GIT_AUTHOR_NAME": "t", "GIT_AUTHOR_EMAIL": "t@t", "GIT_COMMITTER_NAME": "t", "GIT_COMMITTER_EMAIL": "t@t"}
STUB = """#!/bin/bash
echo "{name} $*" >> "$CMDLOG"
if [[ {name} = make || {name} = ninja ]]; then
    [[ -n "$MJS_JOB_ID" && "$PWD" != "$FAKE_LIVE_REPO" ]] || exit 92
fi
if [ "{name}" = make ] && [ "$1" = pc ] && [ -f broken-pc ]; then
    echo "fixture: PC build failed" >&2
    exit 42
fi
[ "{name}" = make ] && [ "$1" = check ] && [ -n "$MOVE_ON_CHECK" ] && git -C "$FAKE_LIVE_REPO" commit -q --allow-empty -m "landed under the run"
[ "{name}" = make ] && [ "$1" = check ] && [ -n "$EDIT_ON_CHECK" ] && echo edited >> "$EDIT_ON_CHECK"
[ "{name}" = make ] && [ "$1" = check ] && [ -n "$MOVE_BRANCH" ] && git -C "$FAKE_LIVE_REPO" update-ref refs/heads/$MOVE_BRANCH $(git -C "$FAKE_LIVE_REPO" commit-tree "$MOVE_BRANCH^{{tree}}" -p "$MOVE_BRANCH" -m moved)
# docunion.py --resolve OUT BASE OURS THEIRS MERGED: "ok as is" writes MERGED to OUT, as the real tool does (mergetip checks every
# docs/claims.md merge with it since m7-uniondup4)
[ "{name}" = python ] && [ "$1" = tools/orch/docunion.py ] && [ "$2" = --resolve ] && cp "$7" "$3"
# vk_compile.py --needed BASE TIP...: 10 = this merge does not need the step `make pc-vk-compile` (m7-gatevk20a), as the real
# tool answers for these fixtures (a.txt, b.txt); VK_NEEDED gives another answer
[ "{name}" = python ] && [ "$1" = tools/pc/vk_compile.py ] && [ "$2" = --needed ] && exit "${{VK_NEEDED:-10}}"
# win_compile.py --needed BASE TIP...: 10 = this merge does not need the step `make pc-win-compile` (m7-wingate20a); WIN_NEEDED gives another answer
[ "{name}" = python ] && [ "$1" = tools/pc/win/win_compile.py ] && [ "$2" = --needed ] && exit "${{WIN_NEEDED:-10}}"
# mjs_job.py refuses a green merge log that never says how many test files ran
[ "{name}" = python ] && [ "$1" = tools/orch/mergetests.py ] && echo "mergetests: no test to run (stub)"
exit 0
"""


def sh(repo, *args):
    return subprocess.run(["git", *args], cwd=repo, capture_output=True, text=True, check=True, env={**os.environ, **GIT_ENV}).stdout.strip()


@pytest.fixture
def repo(tmp_path):
    r = tmp_path / "repo"
    (r / "tools/orch").mkdir(parents=True)
    install(r)
    shutil.copyfile(ROOT / "tools/branches.py", r / "tools/branches.py")
    (r / "config").mkdir(exist_ok=True)
    (r / "config/branches.yaml").write_text("integration: master\nrelease_1_0_tag: null\n")
    (r / ".venv/bin").mkdir(parents=True)
    (r / ".team/orch").mkdir(parents=True)
    for f in ("gate.sh", "mergetip.sh", "mergetests.py"):
        shutil.copy(ROOT / "tools/orch" / f, r / "tools/orch" / f)
    shutil.copy(ROOT / "tools/mml_temp.py", r / "tools/mml_temp.py")
    bins = tmp_path / "bin"
    bins.mkdir()
    for name, path in (("python", r / ".venv/bin/python"), ("ninja", bins / "ninja"), ("make", bins / "make"),
                       ("gate_pytest", r / "tools/orch/gate_pytest.sh")):
        path.write_text(STUB.format(name=name) if name != "gate_pytest" else '#!/bin/bash\necho "gate_pytest rev=$GATE_PYTEST_REV" >> "$CMDLOG"\n')
        path.chmod(0o755)
    (r / ".gitignore").write_text(".team/\n.venv/\n")
    (r / "a.txt").write_text("a\n")
    sh(r, "init", "-q", "-b", "master")
    sh(r, "add", "-A")
    sh(r, "commit", "-qm", "base")
    env = {**os.environ, **GIT_ENV, "PATH": f"{bins}:{os.environ['PATH']}", "CMDLOG": str(tmp_path / "cmds"),
           "MML_TMPDIR": str(tmp_path / "temp")}

    def run(*argv, **kw):
        p = subprocess.run(["bash", str(r / "tools/orch" / argv[0]), *argv[1:]], cwd=r, capture_output=True, text=True, timeout=60,
                           env={**env, **kw})
        cmds = (tmp_path / "cmds").read_text().splitlines() if (tmp_path / "cmds").exists() else []
        return p, cmds
    return r, run


def test_gate_green_names_the_revision_it_started_on_and_passes_it_to_the_pytest_part(repo):
    r, run = repo
    head = sh(r, "rev-parse", "HEAD")
    p, cmds = run("gate.sh", "7")
    log = (r / ".team/orch/gate7.log").read_text()
    assert log.splitlines()[-1] == f"GATE60 GREEN {head[:len(log.split()[-1])]}"
    assert f"gate_pytest rev={head}" in cmds


def test_gate_finishes_pytest_before_starting_pc_suites(repo):
    r, run = repo
    # The stub marks completion after yielding, so launching suites before wait
    # would log them first; no real builds or test suites run in this fixture.
    (r / 'tools/orch/gate_pytest.sh').write_text(
        '#!/bin/bash\nsleep 0.2\necho pytest-finished >> "$CMDLOG"\n')
    sh(r, 'add', 'tools/orch/gate_pytest.sh')
    sh(r, 'commit', '-qm', 'delayed pytest stub')
    _, cmds = run('gate.sh', '14')
    assert cmds.index('pytest-finished') < cmds.index('make pc-test')
    assert cmds.index('pytest-finished') < cmds.index('make pc-san-test')
    assert 'GATE60 GREEN' in (r / '.team/orch/gate14.log').read_text()


def test_a_head_that_moves_during_the_gate_is_not_green(repo):
    r, run = repo
    head = sh(r, "rev-parse", "HEAD")
    p, cmds = run("gate.sh", "8", MOVE_ON_CHECK="1")
    log = (r / ".team/orch/gate8.log").read_text()
    assert sh(r, "rev-parse", "HEAD") != head
    assert "GATE: HEAD moved during the gate" in log and log.splitlines()[-1] == "GATE60 FAILED"


def test_a_tracked_edit_present_at_the_start_is_not_green_and_nothing_builds(repo):
    # review m7-retrolint3 P2: the local stages read the live tree; an uncommitted tracked edit changed what was tested while GREEN
    # named the clean commit
    r, run = repo
    (r / "a.txt").write_text("uncommitted\n")
    p, cmds = run("gate.sh", "9")
    log = (r / ".team/orch/gate9.log").read_text()
    assert "GATE: tracked files differ from" in log and "a.txt" in log and log.splitlines()[-1] == "GATE60 FAILED"
    assert not any(c.startswith(("python", "ninja", "make")) for c in cmds)


def test_a_git_diff_that_fails_is_not_a_clean_tree_and_nothing_builds(repo, tmp_path):
    # review m7-retrolint3fix P2: tree_at_rev piped `git diff` into tr and tested only the (empty) output, so a git error (exit 128,
    # no stdout) read as a clean tree; git's status is now checked first and the gate fails before any build starts
    r, run = repo
    real = shutil.which("git")
    fake = tmp_path / "gitfail"
    fake.mkdir()
    (fake / "git").write_text(f'#!/bin/bash\n[ "$1" = diff ] && {{ echo "fatal: bad object" >&2; exit 128; }}\nexec {real} "$@"\n')
    (fake / "git").chmod(0o755)
    p, cmds = run("gate.sh", "12", PATH=f"{fake}:{tmp_path / 'bin'}:{os.environ['PATH']}")
    log = (r / ".team/orch/gate12.log").read_text()
    assert "failed: the tracked tree is unknown: not green" in log and log.splitlines()[-1] == "GATE60 FAILED"
    assert not any(c.startswith(("python", "ninja", "make", "gate_pytest")) for c in cmds)


@pytest.mark.parametrize("stage", ["start", "end"])
def test_a_failed_head_check_cannot_use_a_sha_from_stdout(repo, tmp_path, stage):
    r, run = repo
    bins = tmp_path / "bin"
    git = bins / "git"
    real = shutil.which("git")
    git.write_text(f"""#!/bin/bash
if [ "$*" = "rev-parse --verify -q HEAD" ] &&
   {{ [ "$FAIL_STAGE" = start ] || [ -e "$CMDLOG" ]; }}; then
  "{real}" "$@"
  exit 128
fi
exec "{real}" "$@"
""")
    git.chmod(0o755)
    _, cmds = run("gate.sh", "13", FAIL_STAGE=stage)
    log = (r / ".team/orch/gate13.log").read_text()
    assert log.splitlines()[-1] == "GATE60 FAILED"
    if stage == "start":
        assert "cannot resolve the tested revision" in log and cmds == []
    else:
        assert "cannot verify HEAD after the gate" in log and "make pc-san-test" in cmds


def test_a_tracked_edit_made_during_the_gate_leaves_head_unchanged_and_is_not_green(repo):
    r, run = repo
    head = sh(r, "rev-parse", "HEAD")
    p, cmds = run("gate.sh", "10", EDIT_ON_CHECK=str(r / "a.txt"))
    log = (r / ".team/orch/gate10.log").read_text()
    assert sh(r, "rev-parse", "HEAD") == head
    assert "GATE: tracked files differ from" in log and log.splitlines()[-1] == "GATE60 FAILED"


@pytest.mark.parametrize("config", ["servbot.yaml", "team-profiles.yaml"])
def test_dirty_tracked_team_config_fails_the_gate_before_builds(repo, config):
    r, run = repo
    (r / "config").mkdir(exist_ok=True)
    path = r / "config" / config
    path.write_text("a: 1\n")
    sh(r, "add", "-A")
    sh(r, "commit", "-qm", "team config")
    path.write_text("a: 2\n")
    p, cmds = run("gate.sh", "11")
    log = (r / ".team/orch/gate11.log").read_text()
    assert "GATE: tracked files differ from" in log and f"config/{config}" in log
    assert log.splitlines()[-1] == "GATE60 FAILED"
    assert not any(c.startswith(("python", "ninja", "make", "gate_pytest")) for c in cmds)


def test_the_users_own_edit_in_team_sh_keeps_the_gate_runnable(repo):
    r, run = repo
    path = r / "tools/team.sh"
    path.write_text("# original\n")
    sh(r, "add", "-A")
    sh(r, "commit", "-qm", "team launcher")
    path.write_text("# local edit\n")
    head = sh(r, "rev-parse", "HEAD")
    p, cmds = run("gate.sh", "11")
    log = (r / ".team/orch/gate11.log").read_text()
    assert "GATE: note: uncommitted edits in allowed files (not gate inputs): tools/team.sh" in log
    assert log.splitlines()[-1] == f"GATE60 GREEN {head[:len(log.split()[-1])]}"


def test_mergetip_merges_the_commit_the_branch_named_when_it_started(repo):
    r, run = repo
    sh(r, "checkout", "-qb", "lane9")
    (r / "b.txt").write_text("b\n")
    sh(r, "add", "-A")
    sh(r, "commit", "-qm", "lane work")
    tip = sh(r, "rev-parse", "HEAD")
    sh(r, "checkout", "-q", "master")
    p, cmds = run("mergetip.sh", "lane9", "lane9", "the work", MOVE_BRANCH="lane9")    # the lane moves while the checks run
    assert p.returncode == 0, p.stdout + p.stderr
    assert sh(r, "rev-parse", "lane9") != tip
    assert sh(r, "rev-parse", "HEAD^2") == tip
    assert sh(r, "log", "-1", "--format=%s") == f"Merge lane9 at {tip}: the work"
    assert cmds[-6:-3] == ["make check", "make pc-check", "make pc"]
    base = sh(r, "rev-parse", "HEAD^1")
    assert cmds[-3] == f"python tools/pc/vk_compile.py --needed {base} {tip}"        # asked, answered no: no step (m7-gatevk20a)
    assert "make pc-vk-compile" not in cmds
    assert cmds[-2] == f"python tools/pc/win/win_compile.py --needed {base} {tip}"   # asked, answered no: no step (m7-wingate20a)
    assert "make pc-win-compile" not in cmds
    assert cmds[-1].startswith("python tools/orch/mergetests.py --base ")           # then the pytest files the merge touches (m7-mergetests1)
    assert "(make check + pc-check + pc + mergetests; push at the next full gate)" in p.stdout


def lane_commit(r):
    sh(r, "checkout", "-qb", "lane9")
    (r / "b.txt").write_text("b\n")
    sh(r, "add", "-A")
    sh(r, "commit", "-qm", "lane work")
    tip = sh(r, "rev-parse", "HEAD")
    sh(r, "checkout", "-q", "master")
    return tip


def test_mergetip_runs_the_vulkan_compile_step_when_the_merge_needs_it(repo):
    """m7-gatevk20a: the merge check asks vk_compile.py --needed with the merge's base and tip; on yes (exit 0) the step
    `make pc-vk-compile` runs after `make pc` and before the pytest selection."""
    r, run = repo
    base, tip = sh(r, "rev-parse", "HEAD"), lane_commit(r)
    p, cmds = run("mergetip.sh", "lane9", "lane9", "the work", VK_NEEDED="0")
    assert p.returncode == 0, p.stdout + p.stderr
    at = cmds.index(f"python tools/pc/vk_compile.py --needed {base} {tip}")
    assert cmds[at - 1] == "make pc" and cmds[at + 1] == "make pc-vk-compile"
    assert cmds[at + 2] == f"python tools/pc/win/win_compile.py --needed {base} {tip}"
    assert cmds[at + 3].startswith("python tools/orch/mergetests.py --base ")
    assert sh(r, "rev-parse", "HEAD^2") == tip


def test_mergetip_runs_the_windows_build_step_when_the_merge_needs_it(repo):
    """m7-wingate20a: the merge check asks win_compile.py --needed with the merge's base and tip; on yes (exit 0) the step
    `make pc-win-compile` runs after the Vulkan check and before the pytest selection."""
    r, run = repo
    base, tip = sh(r, "rev-parse", "HEAD"), lane_commit(r)
    p, cmds = run("mergetip.sh", "lane9", "lane9", "the work", WIN_NEEDED="0")
    assert p.returncode == 0, p.stdout + p.stderr
    at = cmds.index(f"python tools/pc/win/win_compile.py --needed {base} {tip}")
    assert cmds[at - 1] == f"python tools/pc/vk_compile.py --needed {base} {tip}"
    assert cmds[at + 1] == "make pc-win-compile"
    assert cmds[at + 2].startswith("python tools/orch/mergetests.py --base ")
    assert sh(r, "rev-parse", "HEAD^2") == tip


@pytest.mark.parametrize("answer", ["1", "2", "11"])
def test_mergetip_does_not_merge_when_it_cannot_tell_whether_the_windows_step_is_needed(repo, answer):
    """Any answer other than 0 (needed) and 10 (not needed) is a red check: nothing lands, the step is never skipped."""
    r, run = repo
    head = sh(r, "rev-parse", "HEAD")
    lane_commit(r)
    p, cmds = run("mergetip.sh", "lane9", "lane9", "the work", WIN_NEEDED=answer)
    assert p.returncode != 0
    assert sh(r, "rev-parse", "HEAD") == head
    assert "make pc-win-compile" not in cmds
    assert f"windows build: cannot tell whether the merge needs it (exit {answer})" in (r / ".team/orch/mergetip.log").read_text()


@pytest.mark.parametrize("answer", ["1", "2", "11"])
def test_mergetip_does_not_merge_when_it_cannot_tell_whether_the_vulkan_step_is_needed(repo, answer):
    """Any answer other than 0 (needed) and 10 (not needed) is a red check: nothing lands, the step is never skipped."""
    r, run = repo
    head = sh(r, "rev-parse", "HEAD")
    lane_commit(r)
    p, cmds = run("mergetip.sh", "lane9", "lane9", "the work", VK_NEEDED=answer)
    assert p.returncode != 0
    assert sh(r, "rev-parse", "HEAD") == head
    assert "make pc-vk-compile" not in cmds
    assert f"vk compile: cannot tell whether the merge needs it (exit {answer})" in (r / ".team/orch/mergetip.log").read_text()


def test_mergetip_discards_the_candidate_when_the_pc_build_fails(repo):
    r, run = repo
    head = sh(r, "rev-parse", "HEAD")
    sh(r, "checkout", "-qb", "lane9")
    (r / "broken-pc").touch()
    sh(r, "add", "broken-pc")
    sh(r, "commit", "-qm", "break the PC build")
    tip = sh(r, "rev-parse", "HEAD")
    sh(r, "checkout", "-q", "master")

    p, cmds = run("mergetip.sh", "lane9", tip, "broken build")
    log = r / ".team/orch/mergetip.log"
    diagnostic = p.stdout.strip()
    assert diagnostic.startswith("CHECK FAILED (make pc) in lane9 (nothing merged; MJS 261202-")
    assert p.returncode == 1, p.stdout + p.stderr
    assert "fixture: PC build failed" in log.read_text() and log.read_text().splitlines()[-1] == diagnostic
    assert cmds[-3:] == ["make check", "make pc-check", "make pc"]
    assert sh(r, "rev-parse", "HEAD") == head
    assert not (r / ".git/MERGE_HEAD").exists() and sh(r, "diff", "--cached", "--name-only") == ""
    assert sh(r, "worktree", "list", "--porcelain").count("worktree ") == 1
    assert not (r / ".team/orch/merge.log").exists()


def test_mergetip_refuses_a_name_that_is_no_commit(repo):
    r, run = repo
    p, cmds = run("mergetip.sh", "lane9", "no-such-branch", "x")
    assert p.returncode == 2 and p.stdout.strip() == "mergetip.sh: no-such-branch names no commit"


def test_mergetip_union_merges_claims_in_a_scratch_folder_of_its_own(repo):
    # the conflict files went to a fixed scratchpad of an old orchestrator session; with that folder gone the union merge broke
    r, run = repo
    (r / "docs").mkdir()
    (r / "docs/claims.md").write_text("| a | x | open |\n")
    sh(r, "add", "-A")
    sh(r, "commit", "-qm", "claims")
    sh(r, "checkout", "-qb", "lane9")
    (r / "docs/claims.md").write_text("| a | x | open |\n| lane9 | y | open |\n")
    sh(r, "commit", "-qam", "lane row")
    sh(r, "checkout", "-q", "master")
    (r / "docs/claims.md").write_text("| a | x | open |\n| master | z | open |\n")
    sh(r, "commit", "-qam", "master row")
    p, cmds = run("mergetip.sh", "lane9", "lane9", "rows")
    assert p.returncode == 0, p.stdout + p.stderr
    text = (r / "docs/claims.md").read_text()
    assert "| lane9 | y | open |" in text and "| master | z | open |" in text


def _order(cmds, *heads):
    idx = [next(i for i, c in enumerate(cmds) if c.startswith(h)) for h in heads]
    return idx == sorted(idx)


def test_a_merge_that_renames_a_symbol_re_splits_and_rebuilds_expected_before_the_checks(repo):
    # gate128 (2026-11-17): func_8001A968 -> Sound_command_start_voices was merged, ~/MML1's expected/ kept the old name and 7 tests failed
    r, run = repo
    (r / "config").mkdir(exist_ok=True)
    (r / "config/symbols.us.main.txt").write_text("func_8001A968 = 0x8001A968;\n")
    sh(r, "add", "-A")
    sh(r, "commit", "-qm", "symbols")
    sh(r, "checkout", "-qb", "lane9")
    (r / "config/symbols.us.main.txt").write_text("Sound_command_start_voices = 0x8001A968;\n")
    sh(r, "commit", "-qam", "rename")
    sh(r, "checkout", "-q", "master")
    p, cmds = run("mergetip.sh", "lane9", "lane9", "rename")
    assert p.returncode == 0, p.stdout + p.stderr
    assert "python configure.py --version us --force-splat" in cmds and "ninja -j8 expected" in cmds
    assert _order(cmds, "python configure.py", "ninja -j8 expected", "make check")


def test_a_merge_without_symbol_changes_does_not_re_split(repo):
    r, run = repo
    sh(r, "checkout", "-qb", "lane9")
    (r / "b.txt").write_text("b\n")
    sh(r, "add", "-A")
    sh(r, "commit", "-qm", "work")
    sh(r, "checkout", "-q", "master")
    p, cmds = run("mergetip.sh", "lane9", "lane9", "work")
    assert "python configure.py --version us " in [c + " " for c in cmds] and "ninja -j8 expected" in cmds


def test_the_gate_re_splits_when_the_symbol_files_changed_since_the_last_gate(repo, tmp_path):
    r, run = repo
    (r / "config").mkdir(exist_ok=True)
    (r / "config/symbols.us.main.txt").write_text("func_8001A968 = 0x8001A968;\n")
    sh(r, "add", "-A")
    sh(r, "commit", "-qm", "symbols")
    configure = lambda cmds: [c for c in cmds if c.startswith("python configure.py")]  # noqa: E731
    _, cmds = run("gate.sh", "1")
    assert configure(cmds) == ["python configure.py --version us --force-splat"]         # no record of the last gate: re-split
    assert _order(cmds, "python configure.py", "ninja -j8 expected", "make check")
    (tmp_path / "cmds").unlink()
    _, cmds = run("gate.sh", "2")
    assert configure(cmds) == ["python configure.py --version us"]                       # unchanged since gate 1
    (r / "config/symbols.us.main.txt").write_text("Sound_command_start_voices = 0x8001A968;\n")
    sh(r, "commit", "-qam", "rename merged")
    (tmp_path / "cmds").unlink()
    _, cmds = run("gate.sh", "3")
    assert configure(cmds) == ["python configure.py --version us --force-splat"] and "ninja -j8 expected" in cmds
