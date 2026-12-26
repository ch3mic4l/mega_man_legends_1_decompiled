"""Exercise the merge and gate entry points with local, synthetic gitlinks."""
import os
import shlex
import shutil
import subprocess
from pathlib import Path

import pytest

from orch_mjs import install

from tools.pc import configure_pc

ROOT = Path(__file__).resolve().parents[1]
SUB = "tools/libchdr"
UPDATE = "git submodule update --init --recursive --checkout"


@pytest.fixture
def checkout(tmp_path, monkeypatch):
    # This repository is on `integration` and its own config/branches.yaml says so: drop tests/conftest.py's override (m7-cutfix1).
    monkeypatch.delenv("MML_INTEGRATION_BRANCH", raising=False)
    monkeypatch.setenv("GIT_ALLOW_PROTOCOL", "file")
    monkeypatch.setenv("GIT_CONFIG_GLOBAL", "/dev/null")
    monkeypatch.setenv("GIT_CONFIG_NOSYSTEM", "1")
    monkeypatch.setenv("GIT_AUTHOR_NAME", "Submodule Test")
    monkeypatch.setenv("GIT_AUTHOR_EMAIL", "submodule@example.com")
    monkeypatch.setenv("GIT_COMMITTER_NAME", "Submodule Test")
    monkeypatch.setenv("GIT_COMMITTER_EMAIL", "submodule@example.com")
    monkeypatch.setenv("MML_TMPDIR", str(tmp_path / "scratch"))
    repo = tmp_path / "integration"
    monkeypatch.setenv("ORCH_CALLS", str(repo / ".team/calls"))
    origin = tmp_path / "origin"
    origin.mkdir()
    repo.mkdir()
    git(origin, "init", "-qb", "main")
    source = origin / "CMakeLists.txt"
    source.write_text("old pin\n")
    (origin / "imgui.cpp").write_text("// synthetic source\n")
    (origin / "patchable.txt").write_text("upstream\n")
    old = commit(origin, "old pin")
    source.write_text("new pin\n")
    new = commit(origin, "new pin")

    git(repo, "init", "-qb", "integration")
    for directory in ("tools/orch", ".team/orch", ".venv/bin"):
        (repo / directory).mkdir(parents=True)
    install(repo)
    shutil.copyfile(ROOT / "tools/branches.py", repo / "tools/branches.py")
    (repo / "config").mkdir(exist_ok=True)
    (repo / "config/branches.yaml").write_text("integration: integration\nrelease_1_0_tag: null\n")
    for script in ("tools/orch/mergetip.sh", "tools/orch/gate.sh", "tools/mml_temp.py", "tools/maspsx-patch.sh"):
        shutil.copyfile(ROOT / script, repo / script)
    (repo / "tools/maspsx-patch.sh").chmod(0o755)
    (repo / ".gitignore").write_text(".team/\n.venv/\n")
    commit(repo, "base")

    bins = tmp_path / "bin"
    bins.mkdir()
    real_git = shlex.quote(shutil.which("git"))
    write_script(bins / "git", f"""
if [[ "$1 $2" = "submodule update" ]]; then
    echo update >> "$ORCH_CALLS"
fi
exec {real_git} "$@"
""")
    write_script(repo / ".venv/bin/python", """
if [[ "$1" = configure.py ]]; then
    echo configure >> "$ORCH_CALLS"
    if [[ -n "$EXPECT_PIN" ]]; then
        [[ "$(git -C tools/libchdr rev-parse HEAD)" = "$EXPECT_PIN" &&
           -f tools/libchdr/CMakeLists.txt ]] || exit 42
    fi
    if [[ -n "$EXPECT_MASPSX" ]]; then
        [[ "$(cat tools/maspsx/patchable.txt)" = "$EXPECT_MASPSX" ]] || exit 43
    fi
elif [[ "$1" = tools/orch/mergetests.py ]]; then
    [[ -z "$FAIL_PYTEST" ]] || exit 1
    echo "mergetests: no test to run (stub)"
fi
""")
    for path in (bins / "ninja", bins / "make", repo / "tools/orch/gate_pytest.sh"):
        write_script(path, '''
echo "build $*" >> "$ORCH_CALLS"
if [[ -n "$INTERRUPT_BUILD" && "$*" = "$INTERRUPT_BUILD" ]]; then
    kill -TERM "$PPID"
fi
[[ -z "$FAIL_BUILD" || "$*" != "$FAIL_BUILD" ]]
''')
    monkeypatch.setenv("PATH", f"{bins}:{os.environ['PATH']}")
    return repo, origin, old, new


def git(repo, *args):
    return subprocess.run(["git", *args], cwd=repo, check=True, text=True, capture_output=True).stdout.strip()


def commit(repo, message):
    git(repo, "add", "-A")
    git(repo, "commit", "-qm", message)
    return git(repo, "rev-parse", "HEAD")


def write_script(path, text):
    path.write_text("#!/bin/bash\n" + text)
    path.chmod(0o755)


def add_submodule(repo, origin, pin, path=SUB):
    git(repo, "submodule", "add", "-q", str(origin), path)
    git(repo, "config", "-f", ".gitmodules", f"submodule.{path}.ignore", "dirty")
    git(repo / path, "checkout", "-q", pin)
    return commit(repo, "add pinned submodule")


def run(repo, script, *args, **env):
    return subprocess.run(["bash", f"tools/orch/{script}", *args], cwd=repo, text=True,
                          capture_output=True, timeout=60, env={**os.environ, **env})


def merge(repo, **env):
    return run(repo, "mergetip.sh", "lane", "lane", "synthetic change", **env)


def calls(repo):
    path = repo / ".team/calls"
    return path.read_text().splitlines() if path.exists() else []


@pytest.mark.parametrize("unavailable", [False, True], ids=["add", "failed-init"])
def test_merge_adding_a_submodule(checkout, unavailable):
    repo, origin, _, new = checkout
    base = git(repo, "rev-parse", "HEAD")
    git(repo, "checkout", "-qb", "lane")
    tip = add_submodule(repo, origin, new)
    # Give the integration tree an uninitialized worktree and no cached clone.
    git(repo, "submodule", "deinit", "--", SUB)
    shutil.rmtree(repo / ".git/modules" / SUB)
    git(repo, "checkout", "-q", "integration")
    if unavailable:
        origin.rename(origin.with_name("unavailable"))
    result = merge(repo, EXPECT_PIN=new)
    if unavailable:
        assert result.returncode == 1
        assert result.stdout.startswith(f"CHECK FAILED (submodule update: {UPDATE})")
        assert git(repo, "rev-parse", "HEAD") == base
        assert not (repo / ".git/MERGE_HEAD").exists()
        assert git(repo, "ls-files", "--stage", SUB) == ""
        assert "configure" not in calls(repo)
    else:
        assert result.returncode == 0, result.stdout + result.stderr
        assert git(repo, "rev-parse", "HEAD^2") == tip
        assert (repo / SUB / "CMakeLists.txt").read_text() == "new pin\n"
        assert "configure" in calls(repo)


@pytest.mark.parametrize("pytest_failure", [False, True], ids=["repin", "abort-restores-pin"])
def test_merge_repin_preserves_local_patch(checkout, pytest_failure):
    repo, origin, old, new = checkout
    base = add_submodule(repo, origin, old)
    git(repo, "checkout", "-qb", "lane")
    git(repo / SUB, "checkout", "-q", new)
    tip = commit(repo, "repin")
    git(repo, "checkout", "-q", "integration")
    git(repo / SUB, "checkout", "-q", old)
    patch = repo / SUB / "patchable.txt"
    patch.write_text("locally patched\n")
    result = merge(repo, EXPECT_PIN=new, FAIL_PYTEST="1" if pytest_failure else "")
    assert "configure" in calls(repo)
    assert patch.read_text() == "locally patched\n"
    if pytest_failure:
        assert result.returncode == 1 and "CHECK FAILED (pytest: no ids)" in result.stdout
        assert git(repo, "rev-parse", "HEAD") == base
        assert git(repo / SUB, "rev-parse", "HEAD") == old
    else:
        assert result.returncode == 0, result.stdout + result.stderr
        assert git(repo, "rev-parse", "HEAD^2") == tip
        assert git(repo / SUB, "rev-parse", "HEAD") == new


@pytest.mark.parametrize("interrupt", [False, True], ids=["build-fails", "term"])
def test_failed_or_interrupted_worker_leaves_original_pin(checkout, interrupt):
    repo, origin, old, new = checkout
    base = add_submodule(repo, origin, old)
    git(repo, "checkout", "-qb", "lane")
    git(repo / SUB, "checkout", "-q", new)
    tip = commit(repo, "repin")
    git(repo, "checkout", "-q", "integration")
    git(repo / SUB, "checkout", "-q", old)

    result = merge(repo, EXPECT_PIN=new, **{"INTERRUPT_BUILD" if interrupt else "FAIL_BUILD": "pc"})

    if interrupt:
        assert result.returncode == 1 and "CHECK FAILED (MJS:" in result.stdout
    else:
        assert result.returncode == 1 and "CHECK FAILED (make pc)" in result.stdout
    assert git(repo, "rev-parse", "HEAD") == base
    assert not (repo / ".git/MERGE_HEAD").exists()
    assert git(repo, "rev-parse", f":{SUB}") == old
    assert git(repo / SUB, "rev-parse", "HEAD") == old
    assert git(repo, "status", "--porcelain") == ""


def write_maspsx_patch(repo, patched):
    sub = repo / "tools/maspsx"
    source = sub / "patchable.txt"
    source.write_text(f"{patched}\n")
    patch = repo / "tools/maspsx-patches/local.patch"
    patch.parent.mkdir(exist_ok=True)
    patch.write_text(git(sub, "diff", "--", source.name) + "\n")
    git(sub, "restore", "--", source.name)
    return patch


@pytest.mark.parametrize("failure", ["", "pc", "pytest", "patch"])
def test_merge_reapplies_maspsx_patch_set_at_each_pin(checkout, failure):
    repo, origin, old, _ = checkout
    (origin / "patchable.txt").write_text("new upstream\n")
    new = commit(origin, "overlapping new pin")
    add_submodule(repo, origin, old, path="tools/maspsx")
    sub = repo / "tools/maspsx"
    patch = write_maspsx_patch(repo, "old patched")
    base = commit(repo, "old patch set")
    git(repo, "checkout", "-qb", "lane")
    git(sub, "checkout", "-q", new)
    if failure != "patch":
        write_maspsx_patch(repo, "new patched")
    tip = commit(repo, "new pin and patch set")
    git(repo, "checkout", "-q", "integration")
    git(sub, "checkout", "-q", old)
    git(sub, "apply", str(patch))

    result = merge(repo, EXPECT_MASPSX="new patched", FAIL_BUILD="pc" if failure == "pc" else "",
                   FAIL_PYTEST="1" if failure == "pytest" else "")

    log = (repo / ".team/orch/mergetip.log").read_text()
    if failure:
        assert "maspsx-patch: reverted local.patch" not in log
        assert result.returncode == 1
        assert "submodule restore:" not in result.stdout
        assert git(repo, "rev-parse", "HEAD") == base
        assert git(sub, "rev-parse", "HEAD") == old
        assert (sub / "patchable.txt").read_text() == "old patched\n"
        if failure == "pytest":
            assert "CHECK FAILED (pytest: no ids)" in result.stdout
            assert git(repo, "status", "--porcelain") == ""
        else:
            assert not (repo / ".git/MERGE_HEAD").exists()
            assert git(repo, "rev-parse", ":tools/maspsx") == old
            reason = "make pc" if failure == "pc" else "submodule update: cannot apply maspsx patches"
            assert f"CHECK FAILED ({reason})" in result.stdout
    else:
        assert result.returncode == 0, result.stdout + result.stderr
        assert git(repo, "rev-parse", "HEAD^2") == tip
        assert "maspsx-patch: reverted local.patch" in log and "maspsx-patch: applied local.patch" in log
        assert git(sub, "rev-parse", "HEAD") == new
        assert (sub / "patchable.txt").read_text() == "new patched\n"


@pytest.mark.parametrize("already_applied", [False, True])
def test_gate_applies_maspsx_patches_before_configuring(checkout, already_applied):
    repo, origin, old, _ = checkout
    add_submodule(repo, origin, old, path="tools/maspsx")
    patch = write_maspsx_patch(repo, "gate patched")
    commit(repo, "gate patch set")
    if already_applied:
        git(repo / "tools/maspsx", "apply", str(patch))

    run(repo, "gate.sh", "1", EXPECT_MASPSX="gate patched")

    log = (repo / ".team/orch/gate1.log").read_text()
    assert "maspsx-patch: applied local.patch" in log
    if already_applied:
        assert "maspsx-patch: reverted local.patch" in log
    assert log.splitlines()[-1].startswith("GATE60 GREEN ")


def test_merge_without_gitlink_changes_skips_update(checkout):
    repo, origin, old, _ = checkout
    add_submodule(repo, origin, old)
    git(repo, "checkout", "-qb", "lane")
    (repo / "ordinary.txt").write_text("ordinary change\n")
    commit(repo, "ordinary change")
    git(repo, "checkout", "-q", "integration")
    result = merge(repo, EXPECT_PIN=old)
    assert result.returncode == 0, result.stdout + result.stderr
    assert calls(repo)[0] == "configure" and "update" not in calls(repo)


def test_repin_refuses_to_overwrite_a_local_patch(checkout):
    repo, origin, old, new = checkout
    base = add_submodule(repo, origin, old)
    git(repo, "checkout", "-qb", "lane")
    git(repo / SUB, "checkout", "-q", new)
    tip = commit(repo, "repin")
    git(repo, "checkout", "-q", "integration")
    git(repo / SUB, "checkout", "-q", old)
    patch = repo / SUB / "CMakeLists.txt"
    patch.write_text("locally patched build file\n")
    result = merge(repo, EXPECT_PIN=new)
    assert result.returncode == 1
    assert result.stdout.startswith(f"CHECK FAILED (submodule update: {UPDATE})")
    assert git(repo, "rev-parse", "HEAD") == base
    assert not (repo / ".git/MERGE_HEAD").exists()
    assert git(repo / SUB, "rev-parse", "HEAD") == old
    assert patch.read_text() == "locally patched build file\n"
    assert "configure" in calls(repo)


def test_gate_updates_the_checkout_after_a_committed_hand_merge(checkout):
    repo, origin, old, new = checkout
    add_submodule(repo, origin, old)
    git(repo, "checkout", "-qb", "lane")
    git(repo / SUB, "checkout", "-q", new)
    commit(repo, "repin")
    git(repo, "checkout", "-q", "integration")
    git(repo / SUB, "checkout", "-q", old)
    git(repo, "merge", "--no-ff", "--no-edit", "lane")
    run(repo, "gate.sh", "1", EXPECT_PIN=new)
    assert calls(repo)[:2] == ["update", "configure"]
    assert (repo / ".team/orch/gate1.log").read_text().splitlines()[-1].startswith("GATE60 GREEN ")


def test_gate_refuses_an_open_hand_merge_before_updating(checkout):
    repo, origin, old, new = checkout
    add_submodule(repo, origin, old)
    git(repo, "checkout", "-qb", "lane")
    git(repo / SUB, "checkout", "-q", new)
    tip = commit(repo, "repin")
    git(repo, "checkout", "-q", "integration")
    git(repo / SUB, "checkout", "-q", old)
    git(repo, "merge", "--no-ff", "--no-commit", "lane")
    run(repo, "gate.sh", "1", EXPECT_PIN=new)
    assert calls(repo) == []
    assert git(repo, "rev-parse", "MERGE_HEAD") == tip
    assert (repo / ".team/orch/gate1.log").read_text().splitlines()[-2:] == [
        "GATE: a merge is open; finish or abort it before running the gate", "GATE60 FAILED"]


@pytest.mark.parametrize("submodule", [SUB, "tools/imgui"])
@pytest.mark.parametrize("checkout_state", ["missing", "wrong"])
def test_configure_pc_names_the_fix_before_writing_ninja(checkout, submodule, checkout_state, monkeypatch, capsys):
    repo, origin, old, new = checkout
    add_submodule(repo, origin, new)
    if submodule == "tools/imgui":
        add_submodule(repo, origin, new, path=submodule)
        launcher = repo / "src/pc/launcher"
        launcher.mkdir(parents=True)
        (launcher / "launcher.cpp").touch()
    if checkout_state == "missing":
        git(repo, "submodule", "deinit", "--", submodule)
    else:
        git(repo / submodule, "checkout", "-q", old)
    monkeypatch.setattr(configure_pc, "ROOT", repo)
    assert configure_pc.main([]) == 2
    err = capsys.readouterr().err.splitlines()
    assert err == [f"configure_pc: error: {submodule} missing or at the wrong commit: run `{UPDATE} -- {submodule}`"]
    assert not (repo / "build/pc/build.ninja").exists()
