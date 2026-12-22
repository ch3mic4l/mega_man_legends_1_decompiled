"""tools/orch/tippick.py (m7-tippick1): build a tip by picking one task's commits onto the base. Tmp git repos only: a clean
pick, an empty pick, a docs/claims.md conflict, a both-sides append, a real conflict (no branch left) and a file mismatch;
m7-tippick1bfix1: the complete task identity (foo is not foo-bar nor foofix1, r2 is not r1), --chain and --by-claims."""
import re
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
def repo(tmp_path, monkeypatch):
    monkeypatch.setenv("MML_INTEGRATION_BRANCH", "mml1-1.0")   # --base defaults to the integration branch: this repository's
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


def pick(r, tmp_path, capsys, *more, branch="tip-foo", task="m7-foo"):
    wt = tmp_path / f"wt-{branch}"
    code = tippick.main([task, "--lane", "lane9", "--branch", branch, "--worktree", str(wt), "--repo", str(r), *more])
    return code, capsys.readouterr().out, wt


def branch_exists(r, name):
    return subprocess.run(["git", "rev-parse", "-q", "--verify", f"refs/heads/{name}"], cwd=r).returncode == 0


def show(r, rev, path):
    return git(r, "show", f"{rev}:{path}") + "\n"


def test_clean_pick(repo, tmp_path, capsys):
    lane_task(repo)
    code, out, wt = pick(repo, tmp_path, capsys)
    assert code == 0, out
    assert "skip (subject does not name m7-foo)" in out and "m7-bar r1" in out
    assert out.index("pick:") < out.index("tippick: picked")              # the list is printed before any pick
    assert show(repo, "tip-foo", "src/a.c") == "short a;\n"
    assert subprocess.run(["git", "cat-file", "-e", "tip-foo:tools/bar.py"], cwd=repo).returncode != 0
    assert show(repo, "tip-foo", "docs/claims.md") == HEAD + OLD + ROW.format("released")
    assert "cherry picked from commit" in git(repo, "log", "-1", "--format=%B", "tip-foo")
    assert "suggestion (NOT run" in out and "servbot tip add --lane lane9" in out
    assert not wt.exists() and git(repo, "branch", "--show-current") == "mml1-1.0"


def test_picked_claim_releases_other_row(repo, tmp_path, capsys):
    """nearobjshape1: an already released copy and a stale live copy have the same lane and scope."""
    live = OLD.replace("released", "live")
    released = OLD.replace("released", "released (stale copy)")
    other = "| lane2 | m7-bar r1: x | live |\n"
    commit(repo, "shared claims", {"docs/claims.md": HEAD + OLD + live + other})
    git(repo, "checkout", "-q", "lane9")
    git(repo, "merge", "-q", "--no-edit", "mml1-1.0")
    claim = HEAD + OLD + released + other + ROW.format("live")
    sha = commit(repo, "[docs] m7-foo r1: claim", {"docs/claims.md": claim})
    commit(repo, "[docs] m7-bar r1: release", {"docs/claims.md": claim.replace(other, other.replace("live", "released"))})
    code, out, _ = pick(repo, tmp_path, capsys)
    assert code == 0, out
    assert show(repo, "tip-foo", "docs/claims.md") == claim
    assert out.count(f"claims: {sha[:10]} changed: {released}") == 1


def test_picked_claim_missing_on_base(repo, tmp_path, capsys):
    git(repo, "checkout", "-q", "lane9")
    commit(repo, "[docs] m7-foo r1: update", {"docs/claims.md": HEAD + OLD.replace("released", "released yesterday")
                                            + ROW.format("live")})
    git(repo, "checkout", "-q", "mml1-1.0")
    commit(repo, "archive", {"docs/claims.md": HEAD})
    code, out, _ = pick(repo, tmp_path, capsys)
    assert code == 0, out
    assert show(repo, "tip-foo", "docs/claims.md") == HEAD + ROW.format("live")
    assert f"missing on base, skipped: {OLD}" in out


def test_picked_claim_already_removed(repo, tmp_path, capsys):
    git(repo, "checkout", "-q", "lane9")
    sha = commit(repo, "[docs] m7-foo r1: drop old row", {"docs/claims.md": HEAD + ROW.format("live")})
    git(repo, "checkout", "-q", "mml1-1.0")
    commit(repo, "archive", {"docs/claims.md": HEAD})
    code, out, _ = pick(repo, tmp_path, capsys)
    assert code == 0, out
    assert show(repo, "tip-foo", "docs/claims.md") == HEAD + ROW.format("live")
    assert f"claims: {sha[:10]} already removed: {OLD}" in out
    assert "missing on base" not in out


def test_picked_claim_already_present(repo, tmp_path, capsys):
    updated = OLD.replace("released", "released yesterday")
    git(repo, "checkout", "-q", "lane9")
    sha = commit(repo, "[docs] m7-foo r1: update", {"docs/claims.md": HEAD + updated + ROW.format("live")})
    git(repo, "checkout", "-q", "mml1-1.0")
    base = HEAD + updated.replace("| lane1 |", "|  lane1  |")
    commit(repo, "manual update", {"docs/claims.md": base})
    code, out, _ = pick(repo, tmp_path, capsys)
    assert code == 0, out
    assert show(repo, "tip-foo", "docs/claims.md") == base + ROW.format("live")
    assert f"claims: {sha[:10]} already present: {updated}" in out
    assert "missing on base" not in out


def test_picked_claim_scope_and_state(repo, tmp_path, capsys):
    updated = OLD.replace("src/b.c", "src/c.c").replace("released", "live")
    git(repo, "checkout", "-q", "lane9")
    sha = commit(repo, "[docs] m7-foo r1: update", {"docs/claims.md": HEAD + updated + ROW.format("live")})
    git(repo, "checkout", "-q", "mml1-1.0")
    following = OLD.replace("r1:", "r2:")
    commit(repo, "another attempt", {"docs/claims.md": HEAD + OLD + following})
    code, out, _ = pick(repo, tmp_path, capsys)
    assert code == 0, out
    assert show(repo, "tip-foo", "docs/claims.md") == HEAD + updated + following + ROW.format("live"), out
    assert f"claims: {sha[:10]} changed: {updated}" in out
    assert f"removed: {OLD}" not in out and f"added: {updated}" not in out


def test_picked_claim_add_remove_and_release(repo, tmp_path, capsys):
    other = "| lane2 | m7-bar r1: x | live |\n"
    git(repo, "checkout", "-q", "lane9")
    commit(repo, "[docs] m7-foo r1: swap claims", {"docs/claims.md": HEAD + other})
    released = other.replace("live", "released")
    commit(repo, "[docs] m7-foo r1: release", {"docs/claims.md": HEAD + released})
    git(repo, "checkout", "-q", "mml1-1.0")
    extra = "| lane3 | m7-extra r1: y | live |\n"
    commit(repo, "move old row", {"docs/claims.md": HEAD + extra + OLD})
    code, out, _ = pick(repo, tmp_path, capsys)
    assert code == 0, out
    assert show(repo, "tip-foo", "docs/claims.md") == HEAD + extra + released
    assert f"removed: {OLD}" in out and f"added: {other}" in out and f"changed: {released}" in out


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


# m7-tippick1bfix1 (review of m7-tippick1b, P2): the selection matches the COMPLETE task identity: name and attempt.
def test_names_task_complete_identity():
    nt = tippick.names_task
    assert nt("[tools] m7-foo r1: x", "foo")
    assert not nt("[tools] m7-foo-bar r1: x", "foo")                    # a hyphenated name is another task
    assert not nt("[tools] m7-foo-bar: x", "foo") and not nt("[docs] foo-bar: x", "foo")
    assert not nt("[docs] bar-foo: x", "foo")
    assert nt("[tools] m7-foo-bar r1: x", "foo-bar") and not nt("[tools] m7-foo r1: x", "foo-bar")
    assert nt("[docs] claims: mml-m7-foo-r2 row", "foo", "2")            # a prefixed task token
    assert not nt("[docs] claims: mml-m7-foo-r2 row", "foo", "1")
    assert nt("[docs] hard-m7-foo: notes", "foo") and nt("[docs] see .team/m7-foo-r1-report.md", "foo", "1")
    assert not nt("[tools] m7-foo r1: x", "foo", "2")                    # r2 asked: an r1 commit is not it
    assert nt("[tools] m7-foo r2: x", "foo", "2") and nt("[tools] x (m7-foo)", "foo", "2")   # no attempt named: counts
    assert not nt("[tools] m7-foofix1 r1: x", "foo")                      # a fix round only with --chain
    assert nt("[tools] m7-foofix1 r1: x", "foo", chain=True) and nt("[tools] m7-foofix1fix2 r1: x", "foo", chain=True)
    assert not nt("[tools] m7-foofixed r1: x", "foo", chain=True) and not nt("[tools] m7-foo-barfix1 r1: x", "foo", chain=True)
    assert tippick.task_key("mml-m7-foo-bar-r2") == ("foo-bar", "2") and tippick.task_key("m7-foo-bar") == ("foo-bar", None)
    row = tippick.cl.split_cells
    assert tippick.row_is_task(row("| lane9 | m7-foofix1 r1: `x` | live |"), "foo", None, True)
    assert not tippick.row_is_task(row("| lane9 | m7-foofix1 r1: `x` | live |"), "foo", None, False)
    assert not tippick.row_is_task(row("| lane9 | m7-foo-bar r1: `x` | live |"), "foo", None, True)


def test_hyphenated_other_task_not_picked(repo, tmp_path, capsys):
    lane_task(repo, extra=lambda: commit(repo, "[tools] m7-foo-bar r1: another task", {"tools/foobar.py": "y = 2\n"}))
    code, out, _ = pick(repo, tmp_path, capsys)
    assert code == 0, out
    assert any(x.startswith("  skip (subject does not name m7-foo): ") and "m7-foo-bar r1" in x for x in out.splitlines()), out
    assert subprocess.run(["git", "cat-file", "-e", "tip-foo:tools/foobar.py"], cwd=repo).returncode != 0


def test_requested_attempt_only(repo, tmp_path, capsys):
    row2 = "| lane9 | m7-foo r2: `src/c.c` | {} |\n"

    def r2():
        commit(repo, "[docs] m7-foo r2: claim", {"docs/claims.md": HEAD + OLD + ROW.format("released") + row2.format("live")})
        commit(repo, "[main] m7-foo r2: c", {"src/c.c": "int c;\n"})
        commit(repo, "[docs] m7-foo r2: release", {"docs/claims.md": HEAD + OLD + ROW.format("released") + row2.format("released")})
    lane_task(repo)
    git(repo, "checkout", "-q", "lane9")
    r2()
    git(repo, "checkout", "-q", "mml1-1.0")
    code, out, _ = pick(repo, tmp_path, capsys, task="mml-m7-foo-r2")
    assert code == 0, out
    assert "pick: " in out and "skip (subject does not name m7-foo r2): " in out
    picked = [x for x in out.splitlines() if x.startswith("  pick")]
    assert len(picked) == 3 and all("m7-foo r2" in x for x in picked), picked
    assert show(repo, "tip-foo", "src/a.c") == "int a;\n" and show(repo, "tip-foo", "src/c.c") == "int c;\n"
    claims = show(repo, "tip-foo", "docs/claims.md")
    assert row2.format("released") in claims and "m7-foo r1" not in claims    # only the requested attempt's rows


def test_chain_takes_fix_rounds(repo, tmp_path, capsys):
    fix = "| lane9 | m7-foofix1 r1: `src/d.c` | {} |\n"

    def fix1():
        git(repo, "checkout", "-q", "lane9")
        commit(repo, "[docs] m7-foofix1 r1: claim", {"docs/claims.md": HEAD + OLD + ROW.format("released") + fix.format("live")})
        commit(repo, "[main] m7-foofix1 r1: d", {"src/d.c": "int d;\n"})
        commit(repo, "[docs] m7-foofix1 r1: release", {"docs/claims.md": HEAD + OLD + ROW.format("released") + fix.format("released")})
        git(repo, "checkout", "-q", "mml1-1.0")
    lane_task(repo)
    fix1()
    code, out, _ = pick(repo, tmp_path, capsys)
    assert code == 0, out
    assert subprocess.run(["git", "cat-file", "-e", "tip-foo:src/d.c"], cwd=repo).returncode != 0   # no chain: not picked
    code, out, _ = pick(repo, tmp_path, capsys, "--chain", branch="tip-chain")
    assert code == 0, out
    assert "(chain: with its fix rounds)" in out and show(repo, "tip-chain", "src/d.c") == "int d;\n"
    claims = show(repo, "tip-chain", "docs/claims.md")
    assert fix.format("released") in claims and ROW.format("released") in claims


def test_by_claims_takes_unnamed_commit_of_claimed_files(repo, tmp_path, capsys):
    lane_task(repo, extra=lambda: (commit(repo, "[main] a_function: shape", {"src/a.c": "short a; /* shaped */\n"}),
                                   commit(repo, "[main] z_function: other file", {"src/z.c": "int z;\n"})))
    code, out, _ = pick(repo, tmp_path, capsys)
    assert code == 1 and "DIFF src/a.c" in out                          # without it the tip misses the unnamed edit
    code, out, _ = pick(repo, tmp_path, capsys, "--by-claims", branch="tip-claims")
    assert code == 0, out
    assert "--by-claims)" in out and "skip (subject does not name m7-foo): " in out   # src/z.c is not claimed: skipped
    assert show(repo, "tip-claims", "src/a.c") == "short a; /* shaped */\n"
    assert subprocess.run(["git", "cat-file", "-e", "tip-claims:src/z.c"], cwd=repo).returncode != 0


# m7-tippick1bfix2 (review of m7-tippick1bfix1, P2): a mention is read with task_key's own grammar. An attempt suffix is no end
# of the name when more name follows: `m7-foo-r2-bar r1` is task foo-r2-bar r1, not foo r2.
def test_attempt_suffix_followed_by_more_name():
    nt = tippick.names_task
    assert tippick.task_key("m7-foo-r2-bar r1") == ("foo-r2-bar", "1")
    assert not nt("[tools] m7-foo-r2-bar r1: change", "foo", "2")
    assert not nt("[tools] m7-foo-r2-bar r1: change", "foo") and not nt("[tools] mml-m7-foo-r2-bar: x", "foo")
    assert nt("[tools] m7-foo-r2-bar r1: change", "foo-r2-bar", "1")
    assert nt("[docs] see .team/m7-foo-r2-review.md", "foo", "2") and not nt("[docs] see .team/m7-foo-r2-review.md", "foo", "1")


# Every form the fix1 and fix2 tests use: (subject, the task mentions in it as a reader writes them down). For each target,
# names_task agrees with task_key on those mentions (same name, or a fix round with chain; same attempt or either none).
FORMS = [
    ("[tools] m7-foo r1: x", ["m7-foo r1"]),
    ("[tools] m7-foo-bar r1: x", ["m7-foo-bar r1"]),
    ("[tools] m7-foo-bar: x", ["m7-foo-bar"]),
    ("[docs] foo-bar: x", ["foo-bar"]),
    ("[docs] bar-foo: x", ["bar-foo"]),
    ("[docs] claims: mml-m7-foo-r2 row", ["mml-m7-foo-r2"]),
    ("[docs] hard-m7-foo: notes", ["m7-foo"]),
    ("[docs] see .team/m7-foo-r1-report.md", ["m7-foo-r1"]),
    ("[docs] see .team/m7-foo-r2-review.md", ["m7-foo-r2"]),
    ("[tools] m7-foo r2: x", ["m7-foo r2"]),
    ("[tools] x (m7-foo)", ["m7-foo"]),
    ("[tools] m7-foofix1 r1: x", ["m7-foofix1 r1"]),
    ("[tools] m7-foofix1fix2 r1: x", ["m7-foofix1fix2 r1"]),
    ("[tools] m7-foofixed r1: x", ["m7-foofixed r1"]),
    ("[tools] m7-foo-barfix1 r1: x", ["m7-foo-barfix1 r1"]),
    ("[tools] m7-foo-r2-bar r1: change", ["m7-foo-r2-bar r1"]),
    ("[main] x (m7-subrec230b r1)", ["m7-subrec230b r1"]),
    ("[main] m7-subrec230bfix1 r1: x", ["m7-subrec230bfix1 r1"]),
    ("[tools] m7-bar r1: unrelated", ["m7-bar r1"]),
]
TARGETS = [(n, a) for n in ("foo", "foo-bar", "foo-r2-bar", "foofix1", "subrec230b", "bar") for a in (None, "1", "2")]


def test_names_task_agrees_with_task_key_on_every_form():
    def want(ms, n, a, chain):
        stem = re.escape(n) + (r"(?:fix\d+)*" if chain else "")
        return any(re.fullmatch(stem, kn) and (ka is None or a is None or ka == a)
                   for kn, ka in map(tippick.task_key, ms))
    for subject, ms in FORMS:
        for n, a in TARGETS:
            for chain in (False, True):
                assert tippick.names_task(subject, n, a, chain) == bool(want(ms, n, a, chain)), (subject, n, a, chain)


def test_attempt_suffixed_other_task_not_picked(repo, tmp_path, capsys):
    lane_task(repo, extra=lambda: commit(repo, "[tools] m7-foo-r1-bar r1: another task", {"tools/foor1bar.py": "z = 3\n"}))
    code, out, _ = pick(repo, tmp_path, capsys, task="mml-m7-foo-r1")
    assert code == 0, out
    assert any(x.startswith("  skip (subject does not name m7-foo r1): ") and "m7-foo-r1-bar r1" in x for x in out.splitlines()), out
    assert subprocess.run(["git", "cat-file", "-e", "tip-foo:tools/foor1bar.py"], cwd=repo).returncode != 0
    assert show(repo, "tip-foo", "src/a.c") == "short a;\n"


# ---- m7-switch20a: --base defaults to the integration branch of tools/branches.py, never to a literal name

def test_default_base_is_the_configured_integration_branch(repo, tmp_path, capsys, monkeypatch):
    """Only the setting changes: the same pick starts at the other branch's tip, and --base wins over the setting."""
    lane_task(repo)
    git(repo, "branch", "next", "mml1-1.0")
    git(repo, "checkout", "-q", "next")
    tip = commit(repo, "next only", {"n.txt": "n\n"})
    old = git(repo, "rev-parse", "mml1-1.0")
    git(repo, "checkout", "-q", "mml1-1.0")
    assert pick(repo, tmp_path, capsys, branch="tip-old")[0] == 0
    monkeypatch.setenv("MML_INTEGRATION_BRANCH", "next")
    assert pick(repo, tmp_path, capsys, branch="tip-next")[0] == 0
    assert pick(repo, tmp_path, capsys, "--base", "mml1-1.0", branch="tip-arg")[0] == 0
    assert [git(repo, "merge-base", b, "next") for b in ("tip-old", "tip-next", "tip-arg")] == [old, tip, old]


@pytest.mark.parametrize("value", ["bad..ref", "no-such-branch"])
def test_an_unusable_integration_setting_stops_with_2_and_leaves_nothing(repo, tmp_path, capsys, monkeypatch, value):
    lane_task(repo)
    monkeypatch.setenv("MML_INTEGRATION_BRANCH", value)
    code, _out, wt = pick(repo, tmp_path, capsys)
    assert code == 2 and not wt.exists() and not branch_exists(repo, "tip-foo")
