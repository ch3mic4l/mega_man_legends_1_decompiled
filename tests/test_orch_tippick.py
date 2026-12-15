"""tools/orch/tippick.py (m7-tippick1): build a tip by picking one task's commits onto the base. Tmp git repos only: a clean
pick, an empty pick, a docs/claims.md conflict, a both-sides append, a real conflict (no branch left) and a file mismatch."""
import subprocess
import sys
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools/orch"))
import tippick  # noqa: E402

HEAD = "# Claims\n\nIntro text.\n\n| lane | scope | state |\n|---|---|---|\n"
OLD = "| lane1 | m7-old r1: `src/b.c` | released |\n"
ROW = "| lane9 | m7-foo r1: `src/a.c`, `docs/naming/x.md` | {} |\n"


def git(repo, *args):
    return subprocess.run(["git", *args], cwd=repo, text=True, check=True, capture_output=True).stdout.strip()


def write(repo, files):
    for p, s in files.items():
        (repo / p).parent.mkdir(parents=True, exist_ok=True)
        (repo / p).write_text(s)


def commit(repo, msg, files):
    write(repo, files)
    git(repo, "add", "-A")
    git(repo, "commit", "-qm", msg)
    return git(repo, "rev-parse", "HEAD")


@pytest.fixture
def repo(tmp_path):
    r = tmp_path / "repo"
    r.mkdir()
    git(r, "init", "-q", "-b", "mml1-1.0")
    git(r, "config", "user.name", "Tippick test")
    git(r, "config", "user.email", "tippick@example.invalid")
    git(r, "config", "core.hooksPath", "/dev/null")
    commit(r, "init", {"docs/claims.md": HEAD + OLD, "src/a.c": "int a;\n", "docs/naming/x.md": "# x\n\n## first\n"})
    git(r, "branch", "lane9")
    return r


def lane_task(r, extra=None):
    """On lane9: claim, an edit of src/a.c, an unrelated commit, the release."""
    git(r, "checkout", "-q", "lane9")
    commit(r, "[docs] m7-foo r1: claim", {"docs/claims.md": HEAD + OLD + ROW.format("live")})
    commit(r, "[main] m7-foo r1: a is a short", {"src/a.c": "short a;\n"})
    commit(r, "[tools] m7-bar r1: unrelated", {"tools/bar.py": "x = 1\n"})
    if extra:
        extra()
    commit(r, "[docs] m7-foo r1: release claim", {"docs/claims.md": HEAD + OLD + ROW.format("released")})
    git(r, "checkout", "-q", "mml1-1.0")


def pick(r, tmp_path, capsys, *more, branch="tip-foo"):
    wt = tmp_path / f"wt-{branch}"
    code = tippick.main(["m7-foo", "--lane", "lane9", "--branch", branch, "--worktree", str(wt), "--repo", str(r), *more])
    return code, capsys.readouterr().out, wt


def branch_exists(r, name):
    return subprocess.run(["git", "rev-parse", "-q", "--verify", f"refs/heads/{name}"], cwd=r).returncode == 0


def show(r, rev, path):
    return git(r, "show", f"{rev}:{path}") + "\n"


def test_clean_pick(repo, tmp_path, capsys):
    lane_task(repo)
    code, out, wt = pick(repo, tmp_path, capsys)
    assert code == 0, out
    assert "skip (subject does not name foo)" in out and "m7-bar r1" in out
    assert out.index("pick:") < out.index("tippick: picked")              # the list is printed before any pick
    assert show(repo, "tip-foo", "src/a.c") == "short a;\n"
    assert subprocess.run(["git", "cat-file", "-e", "tip-foo:tools/bar.py"], cwd=repo).returncode != 0
    assert show(repo, "tip-foo", "docs/claims.md") == HEAD + OLD + ROW.format("released")
    assert "cherry picked from commit" in git(repo, "log", "-1", "--format=%B", "tip-foo")
    assert "suggestion (NOT run" in out and "servbot tip add --lane lane9" in out
    assert not wt.exists() and git(repo, "branch", "--show-current") == "mml1-1.0"


def test_empty_pick_is_skipped(repo, tmp_path, capsys):
    lane_task(repo)
    commit(repo, "[main] m7-foo r1: landed early", {"src/a.c": "short a;\n"})   # the base already has the change
    code, out, _ = pick(repo, tmp_path, capsys)
    assert code == 0, out
    assert "the pick is empty on this base" in out
    assert show(repo, "tip-foo", "src/a.c") == "short a;\n"


def test_claims_conflict_takes_base_then_sets_task_rows(repo, tmp_path, capsys):
    lane_task(repo)
    other = "| lane6 | m7-zed r1: `src/z.c` | live |\n"
    commit(repo, "[docs] m7-zed r1: claim", {"docs/claims.md": HEAD + OLD + other})   # same spot as the lane's claim
    code, out, _ = pick(repo, tmp_path, capsys)
    assert code == 0, out
    assert "conflict in docs/claims.md: took the base side's file" in out
    assert show(repo, "tip-foo", "docs/claims.md") == HEAD + OLD + other + ROW.format("released")
    assert git(repo, "log", "-1", "--format=%s", "tip-foo").startswith("[docs] claims:")


def test_claims_stale_base_row_replaced(repo, tmp_path, capsys):
    """BASE already holds the task's row live (an earlier tip): it is set to the lane tip's final state, one copy, in place."""
    commit(repo, "[docs] earlier tip", {"docs/claims.md": HEAD + ROW.format("live") + OLD})
    git(repo, "checkout", "-q", "lane9")
    git(repo, "merge", "-q", "--no-edit", "mml1-1.0")
    commit(repo, "[main] m7-foo r1: a", {"src/a.c": "short a;\n"})
    commit(repo, "[docs] m7-foo r1: release claim", {"docs/claims.md": HEAD + ROW.format("released") + OLD})
    git(repo, "checkout", "-q", "mml1-1.0")
    commit(repo, "[docs] m7-zed r1: claim", {"docs/claims.md": HEAD + ROW.format("live") + OLD + "| l6 | m7-zed r1: z | live |\n"})
    code, out, _ = pick(repo, tmp_path, capsys)
    assert code == 0, out
    assert show(repo, "tip-foo", "docs/claims.md") == HEAD + ROW.format("released") + OLD + "| l6 | m7-zed r1: z | live |\n"


def test_both_sides_append_keeps_base_then_task(repo, tmp_path, capsys):
    lane_task(repo, extra=lambda: commit(repo, "[docs] m7-foo r1: naming", {"docs/naming/x.md": "# x\n\n## first\n\n## foo\nf\n"}))
    commit(repo, "[docs] m7-zed r1: naming", {"docs/naming/x.md": "# x\n\n## first\n\n## zed\nz\n"})
    code, out, _ = pick(repo, tmp_path, capsys)
    assert code == 1 and "DIFF docs/naming/x.md" in out     # the tip differs from the lane tip: refused without --allow-diff
    assert not branch_exists(repo, "tip-foo")
    code, out, _ = pick(repo, tmp_path, capsys, "--allow-diff", "docs/naming/x.md")
    assert code == 0, out
    assert "both sides only appended" in out and "additions only" in out
    assert show(repo, "tip-foo", "docs/naming/x.md") == "# x\n\n## first\n\n## zed\nz\n\n## foo\nf\n"


def test_append_merge_units():
    m = "<<<<<<< HEAD\nB1\n||||||| base\n=======\nT1\n>>>>>>> abc (x)\n"
    assert tippick.append_merge("a\n" + m + "z\n") == "a\nB1\nT1\nz\n"
    # an ancestor line both sides keep, each inserting around it
    m2 = "<<<<<<< HEAD\nk\nB\n||||||| base\nk\n=======\nT\nk\n>>>>>>> abc\n"
    assert tippick.append_merge(m2) == "T\nk\nB\n"
    # a side that changes a line is not an append
    assert tippick.append_merge("<<<<<<< HEAD\nB\n||||||| base\nk\n=======\nk\nT\n>>>>>>> abc\n") is None
    assert tippick.append_merge("no markers\n") is None
    assert tippick.task_key("mml-m7-subrec230b-r1") == ("subrec230b", "1")
    assert tippick.task_key("subrec230b") == ("subrec230b", None)
    assert tippick.names_task("[main] x (m7-subrec230b r1)", "subrec230b")
    assert not tippick.names_task("[main] x (m7-subrec230 r1)", "subrec230b")
    assert not tippick.names_task("[main] m7-subrec230bfix1 r1: x", "subrec230b")


def test_real_conflict_leaves_no_branch(repo, tmp_path, capsys):
    lane_task(repo)
    commit(repo, "[main] m7-zed r1: a is a long", {"src/a.c": "long a;\n"})
    code, out, wt = pick(repo, tmp_path, capsys)
    assert code == 1
    assert "conflict in src/a.c is not an append on both sides; stopped" in out
    assert not branch_exists(repo, "tip-foo") and not wt.exists()
    assert "servbot tip add" not in out
    assert str(wt) not in git(repo, "worktree", "list")


def test_file_mismatch(repo, tmp_path, capsys):
    lane_task(repo, extra=lambda: commit(repo, "[main] m7-bar r1: also a", {"src/a.c": "short a; /* bar */\n"}))
    code, out, wt = pick(repo, tmp_path, capsys)
    assert code == 1 and "DIFF src/a.c" in out
    assert not branch_exists(repo, "tip-foo") and not wt.exists()
    # the same file named by --allow-diff is still refused: its change from BASE is not additions only
    code, out, _ = pick(repo, tmp_path, capsys, "--allow-diff", "src/a.c")
    assert code == 1 and "NOT additions only" in out


def test_omit_all_commits_and_usage(repo, tmp_path, capsys):
    lane_task(repo)
    bar = git(repo, "log", "--format=%H", "-1", "--grep", "m7-bar", "lane9")
    code, out, _ = pick(repo, tmp_path, capsys, "--all-commits", "--omit", bar)
    assert code == 0, out
    assert f"omit: {bar[:10]}" in out
    code, out, _ = pick(repo, tmp_path, capsys)                        # the branch exists now: untouched
    assert code == 2 and "already exists" in out and branch_exists(repo, "tip-foo")
    code, out, _ = pick(repo, tmp_path, capsys, "--omit", "mml1-1.0", branch="tip-2")
    assert code == 2 and "is not among the commits" in out
