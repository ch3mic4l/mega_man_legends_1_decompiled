"""tools/orch/tipguard.py (m7-tipguard20a): a tip that also carries work nobody approved is held. Small repositories made here and
Servbot's task list as plain records; nothing is merged, pushed or added. Each `held` case has its nearest `free` neighbour."""
import json
import os
import re
import subprocess
import sys
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path[:0] = [str(ROOT / "tools/orch"), str(ROOT / "tools"), str(ROOT / "tests")]
import orch_automerge as am  # noqa: E402
import tipguard as tg  # noqa: E402
from test_orch_automerge import TIPS, Fake  # noqa: E402

GOOD, BAD = "mml-m7-good-r1", "mml-m7-bad-r1"
CLAIMS = "docs/claims.md"


def git(repo, *args):
    return subprocess.run(["git", *args], cwd=repo, text=True, check=True, capture_output=True).stdout.strip()


def commit(repo, msg, path, text):
    p = repo / path
    p.parent.mkdir(parents=True, exist_ok=True)
    p.write_bytes(text) if isinstance(text, bytes) else p.write_text(text)
    git(repo, "add", "-A")
    git(repo, "commit", "-qm", msg)
    return git(repo, "rev-parse", "HEAD")


@pytest.fixture
def repo(tmp_path):
    r = tmp_path / "repo"
    r.mkdir()
    git(r, "init", "-q", "-b", "base")
    for k, v in (("user.name", "Guard test"), ("user.email", "guard@example.invalid"), ("core.hooksPath", "/dev/null")):
        git(r, "config", k, v)
    commit(r, "init", "a.py", "a = 1\n")
    git(r, "checkout", "-qb", "lane")
    commit(r, "[docs] m7-good r1: claim row live", CLAIMS, "live\n")
    commit(r, "[tools] m7-good r1: the work", "good.py", "g = 1\n")
    return r


def queue(**verdicts):
    """Servbot's records: `good` approved, plus NAME_rN="VERDICT: ..." | a review state | None (no review)."""
    rows, seq = [], 0
    for key, v in {"good_r1": "VERDICT: APPROVE", **verdicts}.items():
        tid = "mml-m7-" + key.replace("_", "-")
        rows.append({"id": tid, "seq": (seq := seq + 1), "role": "code", "of": None, "state": "done", "note": "STATUS: DONE"})
        for i, x in enumerate(v if isinstance(v, list) else [] if v is None else [v]):
            done = x.startswith("VERDICT")
            rows.append({"id": f"{tid}-review{i}", "seq": (seq := seq + 1), "role": "review", "of": tid, "state": "done" if done else x,
                         "note": x if done else None})
    return rows


def ask(repo, rows=None, tasks=(GOOD,), fixes=(), note="", rev="lane"):
    return tg.check(repo, "base", rev, list(tasks), list(fixes), note, "lane", lambda: queue() if rows is None else rows)


def bad(repo, subject="[tools] m7-bad r1: other work", path="bad.py", text="b = 1\n"):
    return commit(repo, subject, path, text)


def test_only_the_tasks_own_commits_go_through(repo):
    assert ask(repo) == (None, [])
    assert [r.kind for r in tg.judge(repo, "base", "lane", [GOOD], [], "", None)] == ["own", "claims"]


@pytest.mark.parametrize("review,verdict", [
    (None, "no review"), ("VERDICT: CHANGES REQUESTED", "CHANGES"), ("VERDICT: APPROVE", None), ("queued", "review not finished"),
    ("ready", "review not finished"), ("running", "review not finished"), ("parked", "review not finished"), ("failed", "review failed"),
    ("cancelled", "no review"), ("VERDICT: APPROVE after changes", "CHANGES"),
    (["VERDICT: CHANGES REQUESTED", "VERDICT: APPROVE"], None), (["VERDICT: APPROVE", "VERDICT: CHANGES REQUESTED"], "CHANGES"),
    (["VERDICT: APPROVE", "cancelled"], None), (["VERDICT: APPROVE", "queued"], "review not finished")])
def test_another_task_is_judged_by_its_latest_review(repo, review, verdict):
    bad(repo)
    bad(repo, text="b = 2\n")
    why, who = ask(repo, queue(bad_r1=review))
    if verdict is None:
        assert (why, who) == (None, [])
    else:
        assert f"m7-bad r1 ({verdict}, 2 commits)" in why and who == ["m7-bad r1"]
        assert "tools/orch/tippick.py mml-m7-good-r1 --lane lane" in why and "\n" not in why


def test_a_task_the_queue_does_not_know_is_held(repo):
    bad(repo)
    assert "m7-bad r1 (no such task, 1 commit)" in ask(repo)[0]


def test_attempts_are_apart_and_a_missing_one_stands_for_all(repo):
    rows = queue(bad_r1="VERDICT: CHANGES REQUESTED", bad_r2="VERDICT: APPROVE")
    bad(repo, "[tools] m7-bad r2: other work")
    assert ask(repo, rows) == (None, [])
    bad(repo, "[tools] m7-bad: other work", text="b = 2\n")
    assert "m7-bad (CHANGES, 1 commit)" in ask(repo, rows)[0]
    assert ask(repo, queue(bad_r1="VERDICT: APPROVE", bad_r2="VERDICT: APPROVE")) == (None, [])


def test_the_tips_own_attempt_is_part_of_its_identity(repo):
    assert "m7-good r1 (CHANGES" in ask(repo, queue(good_r1="VERDICT: CHANGES REQUESTED", good_r2="VERDICT: APPROVE"), tasks=["mml-m7-good-r2"])[0]


@pytest.mark.parametrize("name", ["goodfix1", "good-bar", "xgood"])
def test_a_longer_name_is_another_task(repo, name):
    bad(repo, f"[tools] m7-{name} r1: other work")
    assert ask(repo)[1] == [f"m7-{name} r1"]


def test_a_changes_task_is_carried_only_when_fixes_names_it(repo):
    bad(repo)
    rows = queue(bad_r1="VERDICT: CHANGES REQUESTED")
    assert ask(repo, rows)[1] == ["m7-bad r1"]
    assert ask(repo, rows, fixes=[BAD]) == (None, [])
    assert ask(repo, rows, fixes=["mml-m7-bad-r2"])[1] == ["m7-bad r1"]              # another attempt
    assert ask(repo, queue(bad_r1="running"), fixes=[BAD])[1] == ["m7-bad r1"]       # no changes were asked yet: nothing to carry


def test_a_ruled_carry_in_the_note(repo):
    sha = bad(repo)
    rows = queue(bad_r1="VERDICT: CHANGES REQUESTED")
    for note in ("carry=m7-bad-r1", "last finding ruled: carry=mml-m7-bad-r1,m7-old-r3 (orchestrator)", f"carry={sha[:10]}"):
        assert ask(repo, rows, note=note) == (None, []), note
    for note in ("m7-bad-r1 is a carry", "carry=m7-bad-r2", "nocarry=m7-bad-r1", f"carry={'0' * 10}"):
        assert ask(repo, rows, note=note)[1] == ["m7-bad r1"], note
    for note in ("carry=m7-bad", "carry=", "carry=m7-bad-r1,", "carry=bad-r1", "carry=abc123", "carry=M7-bad-r1"):   # cannot be read
        assert ask(repo, rows, note=note)[1] == ["unchecked"], note


def test_a_carry_prefix_that_fits_two_commits_is_refused(repo, monkeypatch):
    real = tg.log
    monkeypatch.setattr(tg, "log", lambda r, *a: [("abcdef0" + c[7:], s) for c, s in real(r, *a)])
    monkeypatch.setattr(tg, "picks_in_base", lambda *a: set())
    assert "fits more than one commit" in ask(repo, note="carry=abcdef0")[0]


def test_a_subject_without_a_task(repo):
    commit(repo, "[docs] claims: rows moved", CLAIMS, "moved\n")
    git(repo, "commit", "-q", "--allow-empty", "-m", "[docs] nothing")
    assert ask(repo) == (None, [])
    sha = bad(repo, "[tools] good: a bare word is no task")
    why, who = ask(repo)
    assert f"1 commit naming no task ({sha[:10]})" in why and who == [sha]
    assert ask(repo, note=f"carry={sha}") == (None, [])


def test_claims_and_one_more_file_is_no_claim_commit(repo):
    (repo / CLAIMS).write_text("moved\n")
    bad(repo, "[docs] claims: rows moved")
    assert "naming no task" in ask(repo)[0]


def test_the_head_names_the_owner_else_every_task_counts(repo):
    rows = queue(bad_r1="VERDICT: CHANGES REQUESTED")
    bad(repo, "[tools] m7-good r1: the case m7-bad r1 found")
    assert ask(repo, rows) == (None, [])
    for i, subject in enumerate(("[tools] m7-bad r1: for m7-good r1", "[tools] tidy: m7-good r1 and m7-bad r1", "[tools] m7-good r1 + m7-bad r1: both",
                                 "[tools] m7-good r1 with m7-bad r1")):
        git(repo, "checkout", "-q", "--detach", "lane")
        bad(repo, subject, text=f"b = {i + 5}\n")
        assert ask(repo, rows, rev="HEAD")[1] == ["m7-bad r1"], subject


def pick(repo, sha, text=None):
    """SHA picked onto base under another id; lane then merges base, so `git cherry` no longer sees the twin."""
    git(repo, "checkout", "-q", "base")
    git(repo, "commit", "-q", "--allow-empty", "-m", "elsewhere")
    git(repo, "cherry-pick", "-x", sha)
    if text is not None:
        (repo / "bad.py").write_text(text)
        git(repo, "commit", "-qa", "--amend", "--no-edit")
    twin = git(repo, "rev-parse", "HEAD")
    git(repo, "checkout", "-q", "lane")
    git(repo, "merge", "-q", "-X", "ours", "-m", "Merge base into lane", "base")
    return twin


def test_a_pick_with_another_id_is_not_held_even_below_the_merge_base(repo):
    sha = bad(repo)
    twin = pick(repo, sha)
    assert twin != sha and f"+ {sha}" in git(repo, "cherry", "base", "lane")
    assert ask(repo) == (None, [])
    assert [r.kind for r in tg.judge(repo, "base", "lane", [GOOD], [], "", None)].count("in base") == 1


@pytest.mark.parametrize("text", ["b = 2\n", "b  = 1\n"])                             # another value; only white space
def test_a_twin_with_another_patch_is_held(repo, text):
    pick(repo, bad(repo), text)
    assert ask(repo)[1] == ["m7-bad r1"]


def test_binary_twins_are_told_apart(repo):
    sha = bad(repo, path="bad.bin", text=b"\0\1\2")
    git(repo, "checkout", "-q", "base")
    commit(repo, "[tools] m7-bad r1: other work", "bad.bin", b"\0\1\3")
    assert ask(repo)[1] == ["m7-bad r1"]
    git(repo, "reset", "-q", "--hard", "HEAD~1")
    git(repo, "cherry-pick", sha)
    assert ask(repo) == (None, [])


def test_a_pick_the_base_reverted_is_held(repo):
    twin = pick(repo, bad(repo))
    git(repo, "checkout", "-q", "base")
    git(repo, "revert", "--no-edit", twin)
    assert ask(repo)[1] == ["m7-bad r1"]
    git(repo, "commit", "-q", "--amend", "-m", f"Out again\n\nThis reverts commit {twin[:9]}.")
    assert ask(repo)[1] == ["m7-bad r1"]
    git(repo, "commit", "-q", "--amend", "-m", f"Out again\n\nThis reverts commit {'0' * 9}.")        # another commit's revert
    assert ask(repo) == (None, [])


def test_the_forms_of_a_revision(repo):
    """gitrevisions(7): a full or short id, a branch, a full ref, HEAD, an annotated tag; anything that is not one commit is held."""
    sha = bad(repo)
    git(repo, "tag", "-a", "-m", "tag", "v1")
    for rev in (sha, sha[:9], "lane", "refs/heads/lane", "HEAD", "v1"):
        assert ask(repo, rev=rev)[1] == ["m7-bad r1"], rev
    for rev in ("", "-x", "--all", "base..lane", "^lane", "lane:bad.py", "lane^{tree}", "lane base", "0" * 40):
        assert ask(repo, rev=rev)[1] == ["unchecked"], rev


def test_the_order_of_the_records_does_not_matter_their_seq_does(repo):
    bad(repo)
    for reviews, who in ((["VERDICT: APPROVE", "VERDICT: CHANGES REQUESTED"], ["m7-bad r1"]), (["VERDICT: CHANGES REQUESTED", "VERDICT: APPROVE"], [])):
        rows = queue(bad_r1=reviews)
        assert ask(repo, rows)[1] == ask(repo, rows[::-1])[1] == who


def test_a_merge_commit_is_not_judged_but_both_its_sides_are(repo):
    git(repo, "checkout", "-qb", "side", "base")
    bad(repo)
    git(repo, "checkout", "-q", "lane")
    git(repo, "merge", "-q", "--no-ff", "-m", "Merge side for m7-good r1", "side")
    assert ask(repo)[1] == ["m7-bad r1"]                                              # not first-parent
    assert ask(repo, queue(bad_r1="VERDICT: APPROVE")) == (None, [])


def test_a_range_of_merge_commits_only_goes_through(repo):
    git(repo, "branch", "-f", "side", "base")
    git(repo, "checkout", "-q", "side")
    git(repo, "merge", "-q", "--no-ff", "-m", "Merge lane", "lane")
    git(repo, "branch", "-f", "base", "lane")
    assert git(repo, "rev-list", "--count", "base..side") == "1" and ask(repo, rev="side") == (None, [])


def test_each_end_of_the_range_decides(repo):
    before = git(repo, "rev-parse", "lane")
    sha = bad(repo)
    assert ask(repo)[1] == ["m7-bad r1"] and ask(repo, rev=before) == (None, [])      # REV alone
    git(repo, "branch", "-f", "base", sha)
    assert ask(repo) == (None, [])                                                    # BASE alone: all of it is merged


# --- what cannot be checked is held -----------------------------------------------------------------------------------------------
def test_an_empty_task_list_is_held(repo):
    """The planted fault of the brief: the tip's tasks are lost on the way; every commit is the tip's own, yet nothing may merge."""
    for tasks in ([], None):
        why, who = tg.check(repo, "base", "lane", tasks, [], "", "lane", queue)
        assert "the tip names no task" in why and who == ["unchecked"]


@pytest.mark.parametrize("tasks,fixes", [(["m7 good"], []), ([7], []), ([GOOD], ["?"])])
def test_a_task_id_that_cannot_be_read_is_held(repo, tasks, fixes):
    assert ask(repo, tasks=tasks, fixes=fixes)[1] == ["unchecked"]


def test_no_such_revision_or_repository_is_held(repo, tmp_path):
    assert "git rev-parse failed" in ask(repo, rev="nowhere")[0] and ask(repo, rev=None)[1] == ["unchecked"]
    assert ask(tmp_path)[1] == ["unchecked"]
    assert ask(tmp_path / "none")[1] == ["unchecked"]


@pytest.fixture
def faulty(tmp_path, monkeypatch):
    """A PATH where one git subcommand fails, prints nothing or prints rubbish."""
    d, real = tmp_path / "bin", subprocess.run(["which", "git"], capture_output=True, text=True, check=True).stdout.strip()
    d.mkdir()

    def plant(sub, does, call=None):
        (d / "git").write_text(f'#!/bin/sh\ncase "$*" in {call or sub + "*"}) {does};; esac\nexec {real} "$@"\n')
        (d / "git").chmod(0o755)
        monkeypatch.setenv("PATH", f"{d}:{os.environ['PATH']}")
    return plant


@pytest.mark.parametrize("sub", ["rev-parse", "log", "rev-list", "diff-tree", "patch-id"])
def test_each_git_child_that_fails_holds(repo, faulty, sub):
    pick(repo, bad(repo))                                                             # so patch-id runs too; clean without the fault
    assert ask(repo) == (None, [])
    faulty(sub, "exit 1")
    why, who = ask(repo)
    assert f"git {sub} failed (exit 1)" in why and who == ["unchecked"]


@pytest.mark.parametrize("call", ["rev-parse*base*", "rev-parse*lane*", "log*%s*..*", "rev-list*", "log*%s\\ BASE\\ --", "diff-tree\\ --stdin*",
                                  "patch-id*", "log\\ -F*", "diff-tree\\ -z*"])
def test_each_call_of_git_alone_that_fails_holds(repo, tmp_path, faulty, call):
    """The same subcommand is started for more than one question: each call fails alone, all the others work."""
    pick(repo, bad(repo))
    seen = tmp_path / "failed"
    faulty(None, f"echo x >>{seen}; exit 1", call.replace("BASE", git(repo, "rev-parse", "base")))
    why, who = ask(repo)
    assert seen.read_text() == "x\n" and "(exit 1)" in why and who == ["unchecked"]


@pytest.mark.parametrize("sub,does,says", [("log", "exit 0", "git log lists 0 commit(s)"), ("log", "printf 'half'; exit 0", "cut off"),
                                           ("patch-id", "echo what; exit 0", "git patch-id printed 'what'"),
                                           ("rev-list", "exit 0", "git rev-list counts ''")])
def test_a_git_child_that_prints_nothing_or_rubbish_holds(repo, faulty, sub, does, says):
    pick(repo, bad(repo))
    faulty(sub, does)
    assert says in ask(repo)[0]


def test_a_git_child_that_hangs_holds(repo, monkeypatch):
    def hang(argv, **kw):
        raise subprocess.TimeoutExpired(argv, 120)
    monkeypatch.setattr(tg.subprocess, "run", hang)
    assert "did not finish" in ask(repo)[0]


@pytest.mark.parametrize("rows", [[], {}, None, ["x"], [{"id": BAD}], [{**queue()[0], "state": "merging"}], [{**queue()[0], "seq": None}]])
def test_a_task_list_that_cannot_be_read_holds(repo, rows):
    bad(repo)
    assert tg.check(repo, "base", "lane", [GOOD], [], "", "lane", lambda: rows)[1] == ["unchecked"]


@pytest.mark.parametrize("script", ["exit 3", "cat {rows}; exit 3", "echo '['", "echo '[]'"])   # the second: a whole list that approves
def test_servbot_failing_holds(repo, tmp_path, monkeypatch, script):
    d = tmp_path / "sbin"
    d.mkdir()
    (d / "rows").write_text(json.dumps(queue(bad_r1="VERDICT: APPROVE")))
    (d / "servbot").write_text(f"#!/bin/sh\n{script.format(rows=d / 'rows')}\n")
    (d / "servbot").chmod(0o755)
    monkeypatch.setenv("PATH", f"{d}:{os.environ['PATH']}")
    monkeypatch.setenv("MML_INTEGRATION_BRANCH", "base")
    tip = {"id": "t9", "queue": "mml", "lane": "lane", "rev": git(repo, "rev-parse", "lane"), "tasks": [GOOD], "fixes": [], "note": None}
    assert am.Shell(repo).unapproved(tip) == (None, [])                               # Servbot is not needed for the tip's own commits
    bad(repo)
    assert am.Shell(repo).unapproved({**tip, "rev": git(repo, "rev-parse", "lane")})[1] == ["unchecked"]


def test_the_queue_asked_is_the_tips(repo, tmp_path, monkeypatch):
    """The service and the command: only the queue's name differs, and with it the verdict."""
    bad(repo)
    d = tmp_path / "sbin"
    d.mkdir()
    for q, v in (("mml", "VERDICT: APPROVE"), ("other", "VERDICT: CHANGES REQUESTED")):
        (d / q).write_text(json.dumps(queue(bad_r1=v)))
    (d / "servbot").write_text(f'#!/bin/sh\n[ "$1 $2 $3 $5" = "ls --all --queue --json" ] || exit 9\ncat {d}/$4\n')
    (d / "servbot").chmod(0o755)
    monkeypatch.setenv("PATH", f"{d}:{os.environ['PATH']}")
    monkeypatch.setenv("MML_INTEGRATION_BRANCH", "base")
    tip = {"id": "t9", "lane": "lane", "rev": git(repo, "rev-parse", "lane"), "tasks": [GOOD], "fixes": [], "note": None}
    argv = ["lane", "--task", GOOD, "--base", "base", "--repo", str(repo), "--queue"]
    assert am.Shell(repo).unapproved({**tip, "queue": "mml"}) == (None, []) and tg.main([*argv, "mml"]) == 0
    assert am.Shell(repo).unapproved({**tip, "queue": "other"})[1] == ["m7-bad r1"] and tg.main([*argv, "other"]) == 1


def test_servbot_missing_or_hanging_holds(repo, monkeypatch):
    bad(repo)
    real = subprocess.run
    for fault in (FileNotFoundError("servbot"), subprocess.TimeoutExpired("servbot", 60)):
        def run(argv, _fault=fault, **kw):
            if argv[0] == "servbot":
                raise _fault
            return real(argv, **kw)
        monkeypatch.setattr(tg.subprocess, "run", run)
        why, who = tg.check(repo, "base", "lane", [GOOD], [], "", "lane", lambda: tg.servbot_json("ls"))
        assert "servbot ls did not finish" in why and who == ["unchecked"]


def test_no_integration_branch_holds(repo, monkeypatch):
    tip = {"id": "t9", "queue": "mml", "lane": "lane", "rev": git(repo, "rev-parse", "lane"), "tasks": [GOOD], "fixes": [], "note": None}
    for name in ("", "a..b", "gone"):                                                 # refused by tools/branches.py; no such branch
        monkeypatch.setenv("MML_INTEGRATION_BRANCH", name)
        assert am.Shell(repo).unapproved(tip)[1] == ["unchecked"], name


def test_the_approving_note_is_servbots():
    line = re.search(r"^  approve: '\^(.*)\$'$", (ROOT / "config/servbot.yaml").read_text(), re.M)
    assert line and line[1] == tg.APPROVED


# --- the merge service --------------------------------------------------------------------------------------------------------------
HOLD = ("its branch also carries work that is not approved: m7-bad r1 (CHANGES, 22 commits). way out: ...", ["m7-bad r1"])


def test_a_held_tip_wakes_once_and_the_others_merge():
    sh = Fake(TIPS)
    sh.guard = {"t7": HOLD}
    event, _ = am.step(sh, "mml", "m")
    assert event == f"AUTOMERGE tip t7 (lane6 111111111) HELD: {HOLD[0]}" and not sh.ran
    event, _ = am.step(sh, "mml", "m")
    assert "merged decomp" in event and sh.marked == [("t8", "abc1234")]
    sh.tips = [TIPS[1]]
    assert am.step(sh, "mml", "m") is None and len(sh.ran) == 1
    sh.guard = {"t7": ("... m7-bad r1 (review not finished ...", ["m7-bad r1"])}      # another verdict of the same task: not again
    assert am.step(sh, "mml", "m") is None
    sh.guard = {"t7": ("... m7-worse r1", ["m7-bad r1", "m7-worse r1"])}              # something new
    assert "m7-worse r1" in am.step(sh, "mml", "m")[0] and am.step(sh, "mml", "m") is None
    sh.tips = [{**TIPS[1], "rev": "3" * 40}]                                          # another revision
    assert "HELD" in am.step(sh, "mml", "m")[0]
    sh.guard = {}
    assert "merged lane6" in am.step(sh, "mml", "m")[0] and sh.unapproved_said == {}


def test_two_held_tips_are_said_one_poll_each_and_never_batched():
    sh = Fake(TIPS)
    sh.batch_cfg = (True, 4)
    sh.guard = {"t7": HOLD, "t8": HOLD}
    assert "tip t8" in am.step(sh, "mml", "m")[0] and "tip t7" in am.step(sh, "mml", "m")[0]
    assert am.step(sh, "mml", "m") is None and not sh.ran


def test_a_dry_run_says_the_hold_and_records_nothing():
    sh = Fake([TIPS[1]])
    sh.guard = {"t7": HOLD}
    assert "HELD" in am.step(sh, "mml", "m", dry_run=True)[0] and sh.unapproved_said is None


def test_what_was_said_survives_a_restart_and_a_broken_file_says_it_again(tmp_path):
    am.save_unapproved({"t7": {"rev": "1" * 40, "who": ["x"]}}, tmp_path)
    assert am.Shell(tmp_path).load_unapproved() == {"t7": {"rev": "1" * 40, "who": ["x"]}}
    (tmp_path / am.UNAPPROVED_FILE).write_text("{half")
    assert am.Shell(tmp_path).load_unapproved() == {}
    for broken in ("x", {"rev": "1" * 40}, {"rev": "1" * 40, "who": 3}):
        sh = Fake([TIPS[1]])
        sh.guard, sh.unapproved_said = {"t7": HOLD}, {"t7": broken}
        assert "HELD" in am.step(sh, "mml", "m")[0]


# --- the command ------------------------------------------------------------------------------------------------------------------
def test_the_command_prints_the_list_and_its_exit_status(repo, tmp_path, capsys):
    f = tmp_path / "tasks.json"
    f.write_text(json.dumps(queue(bad_r1="VERDICT: CHANGES REQUESTED")))
    argv = ["lane", "--task", GOOD, "--base", "base", "--repo", str(repo), "--tasks-json", str(f)]
    assert tg.main(argv) == 0 and "tipguard: OK: 2 commit(s)" in capsys.readouterr().out
    sha = bad(repo)
    assert tg.main(argv) == 1
    out = capsys.readouterr().out
    assert re.search(rf"^  HELD +{sha[:10]} \[m7-bad r1: CHANGES\]", out, re.M) and "tipguard: HELD: m7-bad r1 (CHANGES, 1 commit)" in out
    assert tg.main(argv + ["--fixes", BAD]) == 0
    f.write_text("{")
    assert tg.main(argv) == 1 and "could not be checked" in capsys.readouterr().out
    for wrong in ([], ["lane"], ["lane", "--tip", "t1"], ["--tip", "t1", "--task", GOOD]):
        with pytest.raises(SystemExit) as e:
            tg.main(wrong)
        assert e.value.code == 2


def test_the_command_reads_an_open_tip(repo, monkeypatch, capsys):
    bad(repo)
    tip = {"rev": git(repo, "rev-parse", "lane"), "tasks": [GOOD], "fixes": [], "note": None, "lane": "lane4"}
    monkeypatch.setattr(tg, "servbot_json", lambda *a: tip if a[0] == "tip" else queue(bad_r1="VERDICT: CHANGES REQUESTED"))
    argv = ["--tip", "t9", "--base", "base", "--repo", str(repo)]
    assert tg.main(argv) == 1 and "--lane lane4" in capsys.readouterr().out
    tip["fixes"] = [BAD]
    assert tg.main(argv) == 0
    del tip["tasks"]
    assert tg.main(argv) == 1


# --- the real case (read-only) ----------------------------------------------------------------------------------------------------
@pytest.mark.skipif("MML_TIPGUARD_TASKS" not in os.environ, reason="needs the two lane commits and a saved `servbot ls --all --json`: "
                    "set MML_TIPGUARD_TASKS to that file (a missing commit then fails)")
def test_the_real_tip_of_12_23():
    base, tasks = "61ab5c7572ab28ac0afd8c31d5b325abe92383a9", ["mml-m7-cuttests20a-r1"]
    rows = json.loads(Path(os.environ["MML_TIPGUARD_TASKS"]).read_text())
    why, who = tg.check(ROOT, base, "e6d57e648d", tasks, [], "", "lane4", lambda: rows)
    print(why)
    assert "m7-optionpairs20a r1 (CHANGES, " in why and "m7-optionpairs20a r1" in who and "m7-evidnamep3a r1" not in who
    assert tg.check(ROOT, base, "25c2a6a63a", tasks, [], "", "lane4", lambda: rows) == (None, [])
