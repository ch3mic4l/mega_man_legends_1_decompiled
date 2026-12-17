"""tools/claimslint.py --range on a shared worktree (m7-gateclaims1, lane-rules C20a): the tip gate's claim coverage judges each
commit against its named task or a unique same-lane claim at the parent, falling back to the gated task.
Nothing here needs game data."""
import subprocess
import sys

import pytest
from test_claimslint import AHEAD, HEAD, TOOL, Range, findings, g, run

import claimslint  # noqa: E402  (test_claimslint put tools/ on the path)


def other(w, scope, state="live", msg="[docs] claims: m7-sub r1 row"):
    """Add or replace the live row of task m7-sub r1 in the same lane as the gated task (m7-demo r1)."""
    w.rows = [x for x in w.rows if "m7-sub r1" not in x] + [f"| lane | m7-sub r1: {scope} | {state} |"]
    return w.commit(msg, {"docs/claims.md": None})


def test_unnamed_commit_inside_own_claim_is_clean(tmp_path):
    # the neighbouring form: the unnamed edit is inside A's own claim (B's row covering the same file changes nothing)
    w = Range(tmp_path)
    w.claim("`tools/a.py`, `src/st0d/text.c`")
    bsha = other(w, "`src/st0d/text.c`")
    w.commit("[st0d] text: a code commit that names no task", {"src/st0d/text.c": "x\n"})
    rc, out, err = w.lint()
    assert rc == 0 and findings(out) == [], out + err
    assert f"1 commit(s) of other tasks judged against their own claim rows (by subject): {bsha}" in out, out
    assert out.splitlines()[-1].endswith("2 own commit(s), 0 merge(s) skipped, 2 path edit(s), 0 finding(s)"), out


def test_commit_naming_task_b_is_attributed_to_b(tmp_path):
    # a subject naming B is B's, judged against B's row, as before (MJS 261209-163421-52face: subrec98/subrec109 in subrec111's range)
    w = Range(tmp_path)
    w.claim("`docs/claims.md` (own row), `tools/a.py`")
    other(w, "`src/st0d/text.c`, `docs/naming/st0d.md`")
    sha = w.commit("[docs] naming/st0d: m7-sub r1 section", {"docs/naming/st0d.md": "n\n"})
    w.commit("[tools] a", {"tools/a.py": "a2\n"})
    other(w, "`src/st0d/text.c`, `docs/naming/st0d.md`", state="released: done", msg="[docs] claims: m7-sub r1 row released")
    w.claim("`docs/claims.md` (own row), `tools/a.py`", state="released: done")
    rc, out, err = w.lint()
    assert rc == 0 and findings(out) == [], out + err
    lines = out.splitlines()
    assert lines[0].startswith("claimslint: --range: 3 commit(s) of other tasks judged against their own claim rows (by subject): ")
    assert f"{sha}" in lines[0] and "(m7-sub r1)" in lines[0] and "row)" not in lines[0], out
    assert lines[-1].endswith("3 own commit(s), 0 merge(s) skipped, 3 path edit(s), 0 finding(s)"), out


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


def test_cli_and_shared_helper_agree_on_unnamed_commit(tmp_path):
    # reportlint [X1] calls claimslint.attributed_findings; the CLI must give the same findings
    import claimslint
    w = Range(tmp_path)
    w.claim("`tools/a.py`")
    other(w, "`src/st0d/text.c`")
    w.commit("[st0d] text: a code commit that names no task", {"src/st0d/text.c": "x\n"})
    rc, out, err = w.lint()
    found, counts, others = claimslint.attributed_findings(w.base, "HEAD", "mml-m7-demo-r1", cwd=str(w.r))
    assert rc == 0 and ["claimslint: range: " + x for x in found] == findings(out), out + err
    assert counts["commits"] == 1 and [(t, h) for _s, t, h in others] == [("m7-sub r1", "subject"), ("m7-sub r1", "coverage")]


# m7-retrotool29 (retro 2026-12-09 #3): the subrec83 shape on the CLI, the tip gate's claimslint --range
def test_cli_attributes_an_interleaved_tasks_commit(tmp_path):
    w = Range(tmp_path)
    w.claim("`tools/a.py`")
    other(w, "`src/st14/text.c`", msg="[docs] claims: subrec75 reopened")           # names no task: a claim-row commit of m7-sub
    sha = w.commit("[st14] m7-sub: restore byte-identical timer stores", {"src/st14/text.c": "x\n"})
    rc, out, err = w.lint()
    assert rc == 0 and findings(out) == [], out + err
    assert f"{sha}" in out and ": other task (m7-sub r1)" in out and "claim-row commit" in out, out


def test_cli_ambiguous_interleaved_commit_fails_closed(tmp_path):
    w = Range(tmp_path)
    w.claim("`tools/a.py`")
    other(w, "`src/st14/text.c`, `tools/a.py`")
    w.commit("[tools] m7-sub: a, which both rows claim", {"tools/a.py": "a9\n"})
    w.commit("[st14] m7-sub r1: with m7-third", {"src/st14/text.c": "y\n"})
    rc, out, err = w.lint()
    f = findings(out)
    assert rc == 1 and len(f) == 2, out + err
    assert "touches tools/a.py, which m7-demo r1's own LIVE row claims" in f[0]
    assert "its subject names m7-sub r1 and also m7-third" in f[1]


# m7-retrotool29fix1 (m7-retrotool29-r1-review.md #1): a subject attributed to the gated task that names a second task fails closed
AMBIG = " (fail closed: not attributed; settle it by hand, e.g. a `reportlint ack [X1]` line naming the task that owns it)"


def _attributed(out, sha):
    """Whether the CLI's `commit(s) of other tasks` line lists SHA."""
    return any(sha in x for x in out.splitlines() if "commit(s) of other tasks" in x)


def _own_two_task(tmp_path, subject):
    tmp_path.mkdir(parents=True, exist_ok=True)
    w = Range(tmp_path)
    w.claim("`tools/a.py`")
    other(w, "`src/st14/text.c`")
    sha = w.commit(subject, {"tools/a.py": "a7\n"})
    return w, sha, w.lint()


def test_cli_own_prefix_subject_naming_a_second_task_fails_closed(tmp_path):
    # the reviewer's example: m7-demo r1 claims tools/a.py; `[tools] m7-demo r1: repair with m7-sub r1` touches it
    subject = "[tools] m7-demo r1: repair with m7-sub r1"
    w, sha, (rc, out, err) = _own_two_task(tmp_path, subject)
    assert rc == 1 and findings(out) == [
        f"claimslint: range: {sha} {subject}: ambiguous attribution: its subject names m7-demo r1 and also m7-sub" + AMBIG], out + err
    assert "other task (m7-sub r1)" in out and not _attributed(out, sha) and out.splitlines()[-1].endswith(
        ", 1 finding(s)"), out


def test_cli_own_attempt_mentioned_later_naming_a_second_task_fails_closed(tmp_path):
    # named_task prefers the own attempt among several attempt mentions: still two tasks, still fail closed
    subject = "[tools] m7-sub r1 fix, see m7-demo r1"
    w, sha, (rc, out, err) = _own_two_task(tmp_path, subject)
    assert rc == 1 and findings(out) == [
        f"claimslint: range: {sha} {subject}: ambiguous attribution: its subject names m7-demo r1 and also m7-sub" + AMBIG], out + err
    assert not _attributed(out, sha) and out.splitlines()[-1].endswith(", 1 finding(s)"), out


def test_cli_own_subject_quoting_the_placeholder_task_is_no_second_task(tmp_path):
    # m7-orchtools1: b81b4d61e9's subject describes the `(...; m7-x)` tag form; `m7-x` is the placeholder, not a second task
    subject = "[tools] m7-demo r1: accepts the task tag as the last '; ' item ((...; m7-x): charged to the gated task)"
    w, sha, (rc, out, err) = _own_two_task(tmp_path / "own", subject)
    assert rc == 0 and findings(out) == [] and not _attributed(out, sha) and "ambiguous" not in out, out + err
    assert out.splitlines()[-1].endswith(", 0 finding(s)"), out
    # the commit is still judged against the own row: the same subject on an unclaimed path is the plain own-row finding
    (tmp_path / "unclaimed").mkdir()
    w = Range(tmp_path / "unclaimed")
    w.claim("`tools/a.py`")
    w.commit(subject, {"tools/b.py": "b7\n"})
    rc, out, err = w.lint()
    assert rc == 1 and len(findings(out)) == 1 and "tools/b.py" in findings(out)[0] and "ambiguous" not in out, out + err
    # a real second task beside the placeholder, and a longer name that only starts like it (with a claim row), still fail closed
    for i, (subject, also) in enumerate([("[tools] m7-demo r1: the (...; m7-x) form, with m7-sub r1", "m7-sub"),
                                         ("[tools] m7-demo r1: repair with m7-x2", "m7-x2"),
                                         ("[tools] m7-demo r1: repair with m7-x-fix", "m7-x-fix")]):
        (tmp_path / f"two{i}").mkdir()
        w = Range(tmp_path / f"two{i}")
        w.rows += ["| lane | m7-x2 r1: `tools/x2.py` | live |", "| lane | m7-x-fix r1: `tools/xfix.py` | live |"]
        w.claim("`tools/a.py`")
        other(w, "`src/st14/text.c`")
        sha = w.commit(subject, {"tools/a.py": "a7\n"})
        rc, out, err = w.lint()
        assert rc == 1 and findings(out) == [
            "claimslint: range: " + f"{sha} {subject}"[:70] + ": ambiguous attribution: its subject names m7-demo r1 and also "
            f"{also}" + AMBIG], (subject, out + err)
    assert claimslint.mentioned("(m7-x) m7-x-r2 m7-x r1 m7-y") == {"m7-y"}


def test_cli_own_subject_naming_a_task_with_no_claim_row_is_no_second_task(tmp_path):
    # m7-orchtools1: bc495dddac's subject quotes two example names no claim row holds (tip gate 261217-083042-52e3f1 failed closed)
    subject = "[tools] m7-demo r1: longer names (m7-x2, m7-x-fix) still fail closed"
    w, sha, (rc, out, err) = _own_two_task(tmp_path / "none", subject)
    assert rc == 0 and findings(out) == [] and not _attributed(out, sha) and "ambiguous" not in out, out + err
    # still the gated task's commit: on an unclaimed path it is the plain own-row finding
    (tmp_path / "unclaimed").mkdir()
    w = Range(tmp_path / "unclaimed")
    w.claim("`tools/a.py`")
    w.commit(subject, {"tools/b.py": "b7\n"})
    rc, out, err = w.lint()
    assert rc == 1 and len(findings(out)) == 1 and "tools/b.py" in findings(out)[0] and "ambiguous" not in out, out + err
    # a row makes the name a task: live at the tip, only in the archive at the tip, or only at the commit's parent
    for where in ("tip", "archive", "parent"):
        (tmp_path / where).mkdir()
        w = Range(tmp_path / where)
        row = "| lane | m7-x2 r1: `tools/x2.py` | released |"
        if where == "archive":
            w.commit("[docs] archive", {"docs/claims-archive.md": HEAD + row + "\n"})
            w.base = g(w.r, "rev-parse", "HEAD")
        else:
            w.rows.append(row)
        w.claim("`tools/a.py`")
        sha = w.commit(subject, {"tools/a.py": "a7\n"})
        if where == "parent":
            w.rows.remove(row)
            w.claim("`tools/a.py`", msg="[docs] demo: claim row, the other row dropped")
        rc, out, err = w.lint()
        assert rc == 1 and findings(out) == [
            "claimslint: range: " + f"{sha} {subject}"[:70] + ": ambiguous attribution: its subject names m7-demo r1 and also "
            "m7-x2" + AMBIG], (where, out + err)
    # a commit attributed to another task keeps failing closed on any second name, row or not
    # (test_cli_ambiguous_interleaved_commit_fails_closed: `m7-sub r1: with m7-third`)


def test_cli_subject_naming_only_the_gated_task_keeps_own_coverage(tmp_path):
    # neighbouring forms that keep today's result: only the own task (prefix, hyphen attempt, bare name), or no task at all
    for i, subject in enumerate(["[tools] m7-demo r1: repair a", "[tools] m7-demo-r1: repair a", "[tools] m7-demo: repair a",
                                 "[tools] repair a, naming no task"]):
        w, sha, (rc, out, err) = _own_two_task(tmp_path / str(i), subject)
        assert rc == 0 and findings(out) == [] and not _attributed(out, sha) and "ambiguous" not in out, (subject, out + err)
        assert out.splitlines()[-1].endswith(", 0 finding(s)"), out
    # and an own-task subject on an unclaimed path is still the plain own-row finding, not an ambiguity
    (tmp_path / "u").mkdir()
    w = Range(tmp_path / "u")
    w.claim("`tools/a.py`")
    sha = w.commit("[tools] m7-demo r1: b, never claimed", {"tools/b.py": "b2\n"})
    rc, out, err = w.lint()
    assert rc == 1 and findings(out) == [f"claimslint: range: {sha} [tools] m7-demo r1: b, never claimed: tools/b.py: "
                                         "not in m7-demo r1's LIVE row at the parent (extend the claim in a commit before the edit)"]


def test_cli_and_shared_helper_agree_on_the_own_two_task_subject(tmp_path):
    import claimslint
    w, sha, (rc, out, err) = _own_two_task(tmp_path, "[tools] m7-demo r1: repair with m7-sub r1")
    found, counts, others = claimslint.attributed_findings(w.base, "HEAD", "mml-m7-demo-r1", cwd=str(w.r))
    assert ["claimslint: range: " + x for x in found] == findings(out) and len(found) == 1, out + err
    assert [(t, h) for _s, t, h in others] == [("m7-sub r1", "subject")] and sha not in [s[:len(sha)] for s, _t, _h in others]


# m7-retrotool29fix2 (m7-retrotool29fix1-r1-review.md #1): the infrastructure cases of `--range` (unknown own task id, a git error,
# git itself unreadable, claims unreadable at a parent) each have a test that asserts the CLI's output AND its disposition: an
# error (exit 2, `claimslint: --range:` on stderr, no summary line) or a fail-closed finding (exit 1), never a pass (exit 0)
def _summary(out):
    return [x for x in out.splitlines() if x.startswith("claimslint: --range ") and "finding(s)" in x]


@pytest.mark.parametrize("task", ["m7-demo", "mml-m7-demo", "demo r1", "m7-demo rX"])
def test_cli_unknown_own_task_id_is_an_error_not_a_pass(tmp_path, task):
    w = Range(tmp_path)
    w.claim("`tools/a.py`")
    w.commit("[tools] a", {"tools/a.py": "a2\n"})
    rc, out, err = w.lint(task)
    assert rc == 2 and out == "" and _summary(out) == [], out + err
    assert err.strip() == f"claimslint: --range: --task {task}: want mml-m7-NAME-rN, m7-NAME-rN or 'm7-NAME rN'", err


@pytest.mark.parametrize("task", ["mml-m7-demo-r1", "m7-demo-r1", "m7-demo r1"])
def test_cli_each_known_own_task_form_is_checked(tmp_path, task):
    # the neighbouring accepted forms: the same range is checked and passes (exit 0, the summary line)
    w = Range(tmp_path)
    w.claim("`tools/a.py`")
    w.commit("[tools] a", {"tools/a.py": "a2\n"})
    rc, out, err = w.lint(task)
    assert rc == 0 and err == "" and findings(out) == [], out + err
    assert _summary(out) == [f"claimslint: --range {w.base}..HEAD: 2 own commit(s), 0 merge(s) skipped, 2 path edit(s), 0 finding(s)"]


@pytest.mark.parametrize("rng", ["0123456789abcdef0123456789abcdef01234567..HEAD", "BASE..no-such-branch"])
def test_cli_git_error_is_an_error_not_a_pass(tmp_path, rng):
    w = Range(tmp_path)
    w.claim("`tools/a.py`")
    rc, out, err = run("--range", rng.replace("BASE", w.base), "--task", "mml-m7-demo-r1", cwd=w.r)
    assert rc == 2 and out == "" and _summary(out) == [], out + err
    assert err.startswith("claimslint: --range: fatal: ") and len(err.strip().splitlines()) >= 1, err


def test_cli_git_not_runnable_is_an_error_not_a_traceback(tmp_path):
    # git itself cannot be run (an OSError: not on PATH, unreadable): exit 2 with one `--range:` line, as a git error is; before
    # m7-retrotool29fix2 the OSError escaped as a traceback (exit 1, the findings exit)
    import os
    w = Range(tmp_path)
    w.claim("`tools/a.py`")
    r = subprocess.run([sys.executable, str(TOOL), "--range", f"{w.base}..HEAD", "--task", "mml-m7-demo-r1"], cwd=w.r,
                       capture_output=True, text=True, env={**os.environ, "PATH": str(tmp_path / "no-bin")})
    assert r.returncode == 2 and r.stdout == "" and "Traceback" not in r.stderr, r.stdout + r.stderr
    assert r.stderr.startswith("claimslint: --range: ") and "'git'" in r.stderr, r.stderr


@pytest.mark.parametrize("claims", [None, "not a table at all\n\x00\x01 binary-ish\n"])
def test_cli_unreadable_claims_at_the_parent_fail_closed(tmp_path, claims):
    # docs/claims.md missing (None) or unparseable at an edit's parent: no row can be read, so the edit is a finding, never a pass
    w = Range(tmp_path)
    w.claim("`tools/a.py`")
    p = w.r / "docs/claims.md"
    if claims is None:
        g(w.r, "rm", "-q", "docs/claims.md")
    else:
        p.write_text(claims)
        g(w.r, "add", "docs/claims.md")
    g(w.r, "commit", "-qm", "[docs] claims gone")
    sha = w.commit("[tools] a", {"tools/a.py": "a2\n"})
    rc, out, err = w.lint()
    assert rc == 1 and findings(out) == [f"claimslint: range: {sha} [tools] a: tools/a.py: no row of m7-demo r1 in docs/claims.md "
                                         "at the parent (claim before the first edit)"], out + err
    assert _summary(out)[0].endswith(", 1 finding(s)"), out


@pytest.mark.parametrize("stacked", [False, True])
def test_earlier_done_unnamed_edits(tmp_path, stacked):
    w = Range(tmp_path)
    other(w, "`tools/b.py`, `docs/b.md`")
    if not stacked:
        w.claim("`tools/a.py`")
    first = w.commit("[tools] change b", {"tools/b.py": "changed"})
    w.rows[-1 if stacked else -2] = "| lane | m7-sub r1: `tools/b.py`, `docs/b.md` | released |"
    last = w.commit("[docs] document and release", {"docs/b.md": "done", "docs/claims.md": None})
    if stacked:
        w.claim("`tools/a.py`")
    rc, out, err = w.lint()
    assert rc == 0, out + err
    for sha in (first, last):
        displayed = g(w.r, "rev-parse", sha)[:10]
        assert f"{displayed}: other task (m7-sub r1); unique parent claim" in out, out


def test_released_task_does_not_hide_next_live_owner(tmp_path):
    w = Range(tmp_path)
    w.claim("`tools/a.py`")
    w.claim("`tools/a.py`", state="released")
    other(w, "`docs/b.md`")
    sha = w.commit("[docs] record survey", {"docs/b.md": "survey"})
    other(w, "`docs/b.md`", state="released")

    rc, out, err = w.lint()
    assert rc == 0, out + err
    assert f"{g(w.r, 'rev-parse', sha)[:10]}: other task (m7-sub r1); unique parent claim" in out
    rc, out, err = w.lint(task="mml-m7-sub-r1")
    assert rc == 0 and not _attributed(out, sha), out + err
    assert "3 own commit(s)" in out, out


def test_unnamed_after_release_cannot_use_dead_claim(tmp_path):
    w = Range(tmp_path)
    other(w, "`tools/b.py`", state="released")
    w.claim("`tools/a.py`")
    w.commit("[tools] change b", {"tools/b.py": "changed"})
    rc, out, err = w.lint()
    assert rc == 1 and "tools/b.py: not in m7-demo r1's LIVE row" in out, out + err


def test_two_covering_tasks_keep_gated_task(tmp_path):
    w = Range(tmp_path)
    w.rows.append("| lane | m7-third r1: `tools/b.py` | live |")
    other(w, "`tools/b.py`")
    w.claim("`tools/a.py`")
    w.commit("[tools] change b", {"tools/b.py": "changed"})
    rc, out, err = w.lint()
    assert rc == 1 and "tools/b.py: not in m7-demo r1's LIVE row" in out, out + err


def test_fix_subject_naming_original_keeps_original(tmp_path):
    w = Range(tmp_path)
    other(w, "`tools/b.py`", state="released")
    w.rows.append("| lane | m7-subfix1 r1: `tools/a.py` | live |")
    w.commit("[docs] m7-subfix1 r1: claim", {"docs/claims.md": None})
    w.commit("[tools] m7-sub r1: fix b", {"tools/b.py": "changed"})
    rc, out, err = w.lint(task="mml-m7-subfix1-r1")
    assert rc == 1 and "tools/b.py: m7-sub r1's row was already released" in out, out + err


def test_later_archive_preserves_parent_evidence(tmp_path):
    w = Range(tmp_path)
    other(w, "`tools/b.py`")
    sha = w.commit("[tools] change b", {"tools/b.py": "changed"})
    other(w, "`tools/b.py`", state="released")
    w.claim("`tools/a.py`")
    # A sweep arrives on the second parent of a merge.
    g(w.r, "checkout", "-qb", "sweep")
    archive = AHEAD + "\n".join(row.replace("| live |", "| released |") for row in w.rows[1:]) + "\n"
    w.rows = w.rows[:1]
    w.commit("[docs] sweep", {"docs/claims.md": None, "docs/claims-archive.md": archive})
    g(w.r, "checkout", "-q", "lane")
    g(w.r, "merge", "--no-ff", "--no-edit", "sweep")
    rc, out, err = w.lint()
    displayed = g(w.r, "rev-parse", sha)[:10]
    assert rc == 0 and f"{displayed}: other task (m7-sub r1)" in out, out + err


def test_own_release_with_unclaimed_edit_cannot_borrow_live_claim(tmp_path):
    w = Range(tmp_path)
    other(w, "`tools/b.py`")
    w.claim("`tools/a.py`")
    w.rows[-1] = w.rows[-1].replace("| live |", "| released |")
    w.commit("[docs] finish", {"docs/claims.md": None, "tools/b.py": "changed"})
    rc, out, err = w.lint()
    assert rc == 1 and "tools/b.py: not in m7-demo r1's LIVE row" in out, out + err


# m7-mergebase1 (tip gate 261214-171309-f52fbf): subrec239's code commits on lane6 end in a bare `(m7-subrec239)` tag; they were
# charged to the gated task (m7-mergebase1) and failed its claimslint
def test_cli_trailing_task_tag_attributes_the_commit(tmp_path):
    w = Range(tmp_path)
    w.claim("`tools/a.py`")
    other(w, "`src/main/game.c`")
    sha = w.commit("[main] game_80043F34: PS1-layout tags follow their views (m7-sub)", {"src/main/game.c": "x\n"})
    rc, out, err = w.lint()
    assert rc == 0 and findings(out) == [], out + err
    assert "2 commit(s) of other tasks" in out and f"{sha}" in out, out
    assert out.splitlines()[-1].endswith("1 own commit(s), 0 merge(s) skipped, 1 path edit(s), 0 finding(s)"), out


# m7-orchtools1 (mainshape1 report 2026-12-17; b54d825ab9, bfc2e5b799): the tag as the last `; ` item of the closing parenthesis
@pytest.mark.parametrize("subject,task", [
    ("[main] game_80043F34: PS1-layout tags follow their views (m7-sub)", "m7-sub"),
    ("[st1d] St1d_step_burst_then_fade: FUNCTIONAL body 42 -> 8 differing lines at the exact 520 B (spawn index read before the row "
     "byte, point offset scaled first; m7-sub)", "m7-sub"),
    ("[st1d] St1d_step: parenthesise sizeof(SVECTOR) so the import parses (no codegen change; m7-sub)", "m7-sub"),
    ("[st1d] St1d_step: one form (the f00 mask (first) moved; m7-sub)  ", "m7-sub"),
    ("[st1d] St1d_step: one form (see m7-sub)", None),
    ("[st1d] St1d_step: one form (m7-sub; no codegen change)", None),
    ("[st1d] St1d_step: one form (no codegen change, m7-sub)", None),
    ("[st1d] St1d_step: one form (no codegen change; m7-sub) and more", None),
    ("[st1d] St1d_step: one form (no codegen change; m7-SUB)", None),
])
def test_trailing_task_re_forms(subject, task):
    m = claimslint.TRAILING_TASK_RE.search(subject)
    assert (m.group(1) if m else None) == task


def test_cli_trailing_task_tag_after_a_semicolon_attributes_the_commit(tmp_path):
    w = Range(tmp_path)
    w.claim("`tools/a.py`")
    other(w, "`src/main/game.c`")
    sha = w.commit("[main] game_80043F34: parenthesise sizeof(SVECTOR) (no codegen change; m7-sub)", {"src/main/game.c": "x\n"})
    rc, out, err = w.lint()
    assert rc == 0 and findings(out) == [], out + err
    assert "2 commit(s) of other tasks" in out and f"{sha}" in out, out


def test_cli_a_task_named_in_a_closing_parenthesis_but_not_as_its_tag_stays_the_gated_tasks(tmp_path):
    w = Range(tmp_path)
    w.claim("`tools/a.py`")
    other(w, "`src/main/game.c`")
    w.commit("[main] game_80043F34: one form (see m7-sub)", {"src/main/game.c": "x\n"})
    rc, out, err = w.lint()
    f = findings(out)
    assert rc == 1 and len(f) == 1 and "src/main/game.c: not in m7-demo r1's LIVE row" in f[0], out + err


def test_cli_a_placeholder_in_capitals_names_no_task(tmp_path):
    # the mergebase1 claim-row subject "... attribution of a bare (m7-NAME) subject" failed closed as naming a second task
    w = Range(tmp_path)
    w.claim("`tools/a.py`")
    w.commit("[tools] m7-demo r1: a follow-up for any m7-NAME tag", {"tools/a.py": "a3\n"})
    rc, out, err = w.lint()
    assert rc == 0 and findings(out) == [], out + err


def test_cli_trailing_task_tag_with_a_second_task_named_stays_the_gated_tasks(tmp_path):
    # a trailing tag is that task's only when no other task is named: here the commit is judged against the gated task's row
    w = Range(tmp_path)
    w.claim("`tools/a.py`")
    other(w, "`src/main/game.c`")
    w.commit("[main] game_80043F34: after m7-third (m7-sub)", {"src/main/game.c": "x\n"})
    rc, out, err = w.lint()
    f = findings(out)
    assert rc == 1 and len(f) == 1 and "src/main/game.c: not in m7-demo r1's LIVE row" in f[0], out + err
