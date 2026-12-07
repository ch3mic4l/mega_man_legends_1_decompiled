"""Servbot's literal git.base follows config/branches.yaml (m7-cutprep1): the check, the sync and the real tree."""
from pathlib import Path
import shutil
import subprocess
import sys

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
import branches

SERVBOT = """queue: mml
git:
  # a comment kept by the sync
  base: master   # trailing comment
  commit_tag: {task: 'x', text: 'y'}

web:
  base: not-this-one
"""


@pytest.fixture
def tree(monkeypatch, tmp_path):
    monkeypatch.delenv("MML_INTEGRATION_BRANCH", raising=False)
    (tmp_path / "config/local").mkdir(parents=True)
    (tmp_path / "config/branches.yaml").write_text("integration: master\nrelease_1_0_tag: null\n")
    (tmp_path / "config/servbot.yaml").write_text(SERVBOT)
    monkeypatch.setattr(branches, "CONFIG", tmp_path / "config/branches.yaml")
    return tmp_path


def check(tree):
    return branches.servbot_check(tree / "config/servbot.yaml", tree / "config/local/servbot.local.yaml")


def test_real_tree_servbot_base_matches_branches_yaml(monkeypatch):
    """The committed config/servbot.yaml names the configured integration branch (the cutover edits branches.yaml + syncs)."""
    monkeypatch.delenv("MML_INTEGRATION_BRANCH", raising=False)
    assert branches.servbot_check(ROOT / "config/servbot.yaml", ROOT / "config/local/does-not-exist.yaml") == []


def test_agreeing_tree_passes(tree):
    assert check(tree) == []
    assert branches.servbot_base(SERVBOT)[0] == "master"


def test_flip_without_sync_fails_then_sync_fixes(tree):
    (tree / "config/branches.yaml").write_text("integration: mml1-1.0\nrelease_1_0_tag: null\n")
    problems = check(tree)
    assert len(problems) == 1 and "'master'" in problems[0] and "'mml1-1.0'" in problems[0]
    assert branches.servbot_sync(tree / "config/servbot.yaml") is True
    assert check(tree) == []
    text = (tree / "config/servbot.yaml").read_text()
    assert text == SERVBOT.replace("  base: master   #", "  base: mml1-1.0   #")   # comments and the web block kept
    assert branches.servbot_sync(tree / "config/servbot.yaml") is False


def test_overlay_git_block_is_flagged(tree):
    (tree / "config/local/servbot.local.yaml").write_text("panes: {}\ngit:\n  base: lane3\n")
    assert any("overrides git.base" in p for p in check(tree))


@pytest.mark.parametrize("text", ["queue: x\n", "git:\n  repo: .\n", "git:\n  base: a\n  base: b\n"])
def test_unreadable_git_base_fails_closed(tree, text):
    (tree / "config/servbot.yaml").write_text(text)
    problems = check(tree)
    assert problems and "servbot.yaml" in problems[0]


def test_cli_exit_codes(tmp_path, monkeypatch):
    monkeypatch.delenv("MML_INTEGRATION_BRANCH", raising=False)
    (tmp_path / "tools").mkdir()
    (tmp_path / "config").mkdir()
    shutil.copy(ROOT / "tools/branches.py", tmp_path / "tools/branches.py")
    (tmp_path / "config/branches.yaml").write_text("integration: mml1-1.0\n")
    (tmp_path / "config/servbot.yaml").write_text(SERVBOT)
    run = lambda *a: subprocess.run([sys.executable, "tools/branches.py", *a], cwd=tmp_path, capture_output=True, text=True)
    assert run("servbot-check").returncode == 1
    assert run("servbot-sync").returncode == 0
    p = run("servbot-check")
    assert p.returncode == 0 and "mml1-1.0" in p.stdout
    assert run("bogus").returncode == 2
