"""tools/pc/build_rev.py: a checkout's own revision against the one a snapshot build names in MML_BUILD_REV (synthetic git trees, no build).
The PC build's MJS worker, revision and hash checks: tests/test_mjs_wire.py."""
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools/pc"))
import build_rev  # noqa: E402


def git_tree(tree):
    """Make `tree` a git checkout with one commit; -> HEAD."""
    git = ["git", "-C", str(tree), "-c", "user.name=t", "-c", "user.email=t@t", "-c", "commit.gpgsign=false"]
    subprocess.run(git + ["init", "-q"], check=True)
    (tree / "a.c").write_text("1")
    (tree / ".gitignore").write_text("build/\n")      # as in the repo: build outputs (and stale sidecars) are no build inputs
    subprocess.run(git + ["add", "a.c", ".gitignore"], check=True)
    subprocess.run(git + ["commit", "-qm", "a"], check=True)
    return subprocess.run(git + ["rev-parse", "HEAD"], check=True, capture_output=True, text=True).stdout.strip()


def test_git_state_ignores_the_environment_and_tree_state_honours_it(tmp_path, monkeypatch):
    head = git_tree(tmp_path)
    monkeypatch.setenv(build_rev.ENV, "f" * 40 + "+dirty")
    assert build_rev.git_state(tmp_path) == (head, False)
    assert build_rev.tree_state(tmp_path) == ("f" * 40, True)
