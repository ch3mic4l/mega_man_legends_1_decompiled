"""tools/claimslint.py --range on a shared worktree (m7-gateclaims1, lane-rules C20a): the tip gate's claim coverage judges each
commit against the claim rows of the task it belongs to, as reportlint's [X1] does: the task its subject names, else the one other
live task of the same lane whose row covers all its paths (code commits name their unit, not their task), else the gated task.
Nothing here needs game data."""
from test_claimslint import Range, findings


def other(w, scope, state="live", msg="[docs] claims: m7-sub r1 row"):
    """Add or replace the live row of task m7-sub r1 in the same lane as the gated task (m7-demo r1)."""
    w.rows = [x for x in w.rows if "m7-sub r1" not in x] + [f"| lane | m7-sub r1: {scope} | {state} |"]
    return w.commit(msg, {"docs/claims.md": None})


def test_other_tasks_commits_covered_by_their_own_row_are_clean(tmp_path):
    # MJS 261209-163421-52face: subrec98/subrec109 commits in subrec111's range were judged against subrec111's rows
    w = Range(tmp_path)
    other(w, "`src/st0d/text.c`, `docs/naming/st0d.md`")
    w.commit("[st0d] text: a code commit that names no task", {"src/st0d/text.c": "x\n"})
    w.claim("`docs/claims.md` (own row), `tools/a.py`")
    w.commit("[docs] naming/st0d: m7-sub r1 section", {"docs/naming/st0d.md": "n\n"})
    w.commit("[tools] a", {"tools/a.py": "a2\n"})
    other(w, "`src/st0d/text.c`, `docs/naming/st0d.md`", state="released: done", msg="[docs] claims: m7-sub r1 row released")
    w.claim("`docs/claims.md` (own row), `tools/a.py`", state="released: done")
    rc, out, err = w.lint()
    assert rc == 0 and findings(out) == [], out + err
    assert "4 commit(s) of other tasks judged against their own claim rows (by subject 3, by live row 1)" in out, out
    assert out.splitlines()[-1].endswith("3 own commit(s), 0 merge(s) skipped, 3 path edit(s), 0 finding(s)"), out


def test_other_tasks_commit_not_covered_by_its_own_row_names_that_task(tmp_path):
    w = Range(tmp_path)
    other(w, "`src/st0d/text.c`")
    w.claim("`docs/claims.md` (own row), `tools/a.py`")
    sha = w.commit("[docs] naming/st0d: m7-sub r1 section", {"docs/naming/st0d.md": "n\n"})
    w.commit("[tools] a", {"tools/a.py": "a2\n"})
    rc, out, err = w.lint()
    f = findings(out)
    assert rc == 1 and len(f) == 1, out + err
    assert f[0].startswith(f"claimslint: range: {sha}") and "docs/naming/st0d.md" in f[0] and "not in m7-sub r1's LIVE row" in f[0]


def test_unnamed_commit_no_row_covers_stays_the_gated_tasks(tmp_path):
    # a code commit naming no task that no other live row of the lane covers whole is the gated task's, as before
    w = Range(tmp_path)
    other(w, "`src/st0d/text.c`")
    w.claim("`docs/claims.md` (own row), `tools/a.py`")
    w.commit("[st0d] text: and one more file", {"src/st0d/text.c": "x\n", "src/st0d/data.c": "d\n"})
    rc, out, err = w.lint()
    f = findings(out)
    assert rc == 1 and len(f) == 2 and all("m7-demo r1" in x for x in f), out + err


def test_unnamed_commit_covered_by_another_lanes_row_stays_the_gated_tasks(tmp_path):
    # Range's lane9 row (m7-other r1) claims tools/other.py: another lane's claim never takes a commit of this worktree
    w = Range(tmp_path)
    w.claim("`docs/claims.md` (own row), `tools/a.py`")
    w.commit("[tools] misc: names no task (a bare `other:` subject would name m7-other)", {"tools/other.py": "o\n"})
    rc, out, err = w.lint()
    f = findings(out)
    assert rc == 1 and len(f) == 1 and "tools/other.py" in f[0] and "m7-demo r1" in f[0], out + err


def test_own_commits_judged_as_before(tmp_path):
    # the gated task's own unclaimed edit still fails, even with another task's row live in the lane
    w = Range(tmp_path)
    other(w, "`src/st0d/text.c`")
    w.claim("`docs/claims.md` (own row), `tools/a.py`")
    w.commit("[tools] demo: b, never claimed", {"tools/b.py": "b2\n"})
    w.commit("[tools] a and the other task's file, naming no task", {"tools/a.py": "a3\n", "src/st0d/text.c": "y\n"})
    rc, out, err = w.lint()
    f = findings(out)
    assert rc == 1 and len(f) == 2, out + err
    assert "tools/b.py" in f[0] and "src/st0d/text.c" in f[1] and all("m7-demo r1" in x for x in f)
