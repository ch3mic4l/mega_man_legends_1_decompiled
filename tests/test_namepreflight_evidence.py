"""tools/namepreflight.py --evidence: the stale-claim rule's verdicts on throwaway repositories with a fake Servbot (no game data)."""
import argparse
import datetime
import subprocess
import sys
import time
from pathlib import Path

import pytest

sys.path.insert(0, str(Path(__file__).resolve().parent.parent / "tools"))
sys.path.insert(0, str(Path(__file__).resolve().parent))
import namepreflight  # noqa: E402
from test_namepreflight import FILE, claims, make_repo, rename, run, write  # noqa: E402

NEW = datetime.datetime(2026, 11, 20).timestamp()  # after the queue log start (2026-10-23)
OLD = datetime.datetime(2026, 10, 10).timestamp()  # before it
ROW = ("lane1", "m7-families5 r1: st05/talk_npcs.c 80111898 actor", "in review")


def task(tid, state="done", created=NEW, of=None, note=None, lane=None):
    return {"id": tid, "state": state, "created": created, "started": created + 60, "finished": created + 3600, "of": of,
            "note": note, "lane": lane}


def subdir(tmp_path):
    """A second fixture repository's parent directory."""
    d = tmp_path / "b"
    d.mkdir()
    return d


@pytest.fixture
def servbot(monkeypatch):
    monkeypatch.delenv("SERVBOT_TASK", raising=False)
    tasks = []
    monkeypatch.setattr(namepreflight, "servbot_tasks", lambda: list(tasks))
    monkeypatch.setattr(namepreflight, "servbot_tips", lambda: [])  # m7-harden4: never the real queue's tips
    return tasks


def master_commit(repo, subject, merge=False, work="side work"):
    """A commit on master with SUBJECT (a real --no-ff merge of a side branch whose one commit is WORK when MERGE), then back
    to swfix."""
    run(repo, "checkout", "-q", "master")
    if merge:
        run(repo, "checkout", "-q", "-b", "side")
        write(repo, "docs/side.txt", subject + "\n")
        run(repo, "add", "-A")
        run(repo, "commit", "-q", "-m", work)
        run(repo, "checkout", "-q", "master")
        run(repo, "merge", "-q", "--no-ff", "-m", subject, "side")
        run(repo, "branch", "-q", "-D", "side")
    else:
        write(repo, "docs/master.txt", subject + "\n")
        run(repo, "add", "-A")
        run(repo, "commit", "-q", "-m", subject)
    run(repo, "checkout", "-q", "swfix")
    return run(repo, "rev-parse", "master")


def step0(repo):
    run(repo, "merge", "-q", "--no-edit", "master")
    return run(repo, "rev-parse", "HEAD")


def check(repo, base, capsys, *extra, rule="base"):
    """The --evidence run; RULE `base` (the base rule and clauses i-iii, which the tests up to m7-harden3 r1 row 1 cover) or
    `23` (ruling 23's live test, the default since m7-harden3 r1 row 3)."""
    code = namepreflight.main([f"{base}..HEAD", "--repo", str(repo), "--lane", "swfix", "--evidence", "--rule", rule, *extra])
    out = capsys.readouterr().out
    return code, out, [ln for ln in out.splitlines() if ln.startswith("| `")]


def verdicts(table):
    return [ln.split(" | ")[3] for ln in table]


def test_released_by_a_merge_title(tmp_path, capsys, servbot):
    repo, base = make_repo(tmp_path, ROW)
    servbot += [task("mml-m7-families5-r1"), task("mml-m7-families5-r1-review", of="mml-m7-families5-r1",
                                                  note="VERDICT: APPROVE")]
    sha = master_commit(repo, "Merge lane1 at abc: lane1 families5 (names)", merge=True)
    base = step0(repo)
    rename(repo)
    code, out, table = check(repo, base, capsys)
    assert code == 0, out
    (row,) = table
    assert "**released**" in row
    assert "servbot `mml-m7-families5-r1`: done" in row
    assert "review `mml-m7-families5-r1-review`: VERDICT: APPROVE" in row
    assert "open fix rounds: none" in row
    assert f"master {sha[:10]}" in row and "Merge lane1 at abc: lane1 families5" in row
    assert "docs/claims.md:5 at master" in row
    assert out.rstrip().endswith("namepreflight: OK evidence (4 rename(s) in 4 file(s); 1 released)")


def test_whole_word_families5_is_not_families50(tmp_path, capsys, servbot):
    repo, _ = make_repo(tmp_path, ROW)
    servbot.append(task("mml-m7-families5-r1"))
    master_commit(repo, "Merge lane1 at abc: lane1 families50 and families5x and xfamilies5", merge=True)
    base = step0(repo)
    rename(repo)
    code, out, table = check(repo, base, capsys)
    assert code == 1
    assert verdicts(table) == ["**LIVE**"]
    assert "master: no landed task commit or merge title names `families5`" in table[0]
    assert out.rstrip().endswith("namepreflight: LIVE 1 claim row(s) over renamed files (4 file(s); 1 LIVE)")


def test_m7_prefix_and_plain_subjects_count(tmp_path, capsys, servbot):
    repo, _ = make_repo(tmp_path, ROW)
    servbot.append(task("mml-m7-families5-r1"))
    master_commit(repo, "[docs] m7-families50 r1: claims")
    sha = master_commit(repo, "Merge lane1 at abc: lane1 names", merge=True, work="[sym] m7-families5 r1: three names")
    base = step0(repo)
    rename(repo)
    code, out, table = check(repo, base, capsys)
    assert code == 0, out
    assert verdicts(table) == ["**released**"]
    side = run(repo, "rev-parse", f"{sha}^2")
    assert f"master {sha[:10]}" in table[0] and f"lands {side[:10]}: \"[sym] m7-families5 r1: three names\"" in table[0]


def test_earliest_first_parent_subject_is_cited(tmp_path, capsys, servbot):
    repo, _ = make_repo(tmp_path, ROW)
    servbot.append(task("mml-m7-families5-r1"))
    first = master_commit(repo, "Merge lane1 at abc: lane1 families5", merge=True)
    master_commit(repo, "Merge lane1 at def: lane1 families5 fix", merge=True)
    base = step0(repo)
    rename(repo)
    _code, _out, table = check(repo, base, capsys)
    assert f"master {first[:10]}" in table[0]


def test_open_fix_round_is_live(tmp_path, capsys, servbot):
    repo, _ = make_repo(tmp_path, ROW)
    servbot += [task("mml-m7-families5-r1"), task("mml-m7-families5fix-r1"), task("mml-m7-families5fix2-r1", "running"),
                task("mml-m7-families50fix-r1", "running"), task("mml-m7-families5fix3-r1", "cancelled")]
    master_commit(repo, "Merge lane1 at abc: lane1 families5", merge=True)
    base = step0(repo)
    rename(repo)
    code, _out, table = check(repo, base, capsys)
    assert code == 1
    assert verdicts(table) == ["**LIVE**"]
    assert "open fix rounds: `mml-m7-families5fix2-r1` (running), `mml-m7-families5fix3-r1` (cancelled)" in table[0]
    assert "families50fix" not in table[0]


def test_done_but_not_on_master_is_live(tmp_path, capsys, servbot):
    repo, base = make_repo(tmp_path, ROW)
    servbot.append(task("mml-m7-families5-r1"))
    rename(repo)
    code, _out, table = check(repo, base, capsys)
    assert code == 1
    assert verdicts(table) == ["**LIVE**"]
    assert "master: no landed task commit or merge title names `families5`" in table[0]


def test_not_done_is_live(tmp_path, capsys, servbot):
    repo, _ = make_repo(tmp_path, ROW)
    servbot.append(task("mml-m7-families5-r1", "running"))
    master_commit(repo, "[docs] claims for m7-families5")
    base = step0(repo)
    rename(repo)
    code, _out, table = check(repo, base, capsys)
    assert code == 1
    assert verdicts(table) == ["**LIVE**"]
    assert "`mml-m7-families5-r1`: running" in table[0]


def test_task_names_with_and_without_m7_and_rN(tmp_path, capsys, servbot):
    # the row says r1; Servbot holds a failed r1 and a done r2 under the `m7-` name: the latest attempt counts.
    repo, _ = make_repo(tmp_path, ROW)
    servbot += [task("mml-m7-families5-r1", "failed"), task("mml-m7-families5-r2")]
    master_commit(repo, "Merge lane1 at abc: lane1 families5", merge=True)
    base = step0(repo)
    rename(repo)
    code, _out, table = check(repo, base, capsys)
    assert code == 0 and "servbot `mml-m7-families5-r2`: done" in table[0]
    # a task kept without the `m7-` prefix and without `-rN` (2026-10-23 style)
    repo2, _ = make_repo(subdir(tmp_path), ROW)
    servbot[:] = [task("mml-families5")]
    master_commit(repo2, "Merge swfix at b42: m7-families5 (names)", merge=True)
    base2 = step0(repo2)
    rename(repo2)
    code, _out, table = check(repo2, base2, capsys)
    assert code == 0 and "servbot `mml-families5`: done" in table[0] and "**released**" in table[0]


def test_pre_log_unknown_task_row_done(tmp_path, capsys, servbot):
    repo, _ = make_repo(tmp_path, ("3", "m7-card-t9m: st05/talk_npcs.c path", "done 2026-10-11 (merged)"))
    sha = master_commit(repo, "Merge lane3 at abc: m7-card-t9m (the slot-2 path)", merge=True)
    base = step0(repo)
    rename(repo)
    code, out, table = check(repo, base, capsys)
    assert code == 0, out
    assert verdicts(table) == ["**pre-log**"]
    assert "servbot: no task `card-t9m`" in table[0] and f"master {sha[:10]}" in table[0]
    assert "the row says done/merged/released" in table[0]


def test_pre_log_known_old_task_row_merged(tmp_path, capsys, servbot):
    repo, _ = make_repo(tmp_path, ("lane1", "m7-families5: st05/talk_npcs.c", "merged at 1234"))
    servbot.append(task("mml-m7-families5", created=OLD))
    master_commit(repo, "Merge lane1: m7-families5", merge=True)
    base = step0(repo)
    rename(repo)
    code, _out, table = check(repo, base, capsys)
    assert code == 0 and verdicts(table) == ["**pre-log**"]


def test_pre_log_row_not_done_is_live(tmp_path, capsys, servbot):
    repo, _ = make_repo(tmp_path, ("3", "m7-card-t9m: st05/talk_npcs.c path", "in progress"))
    master_commit(repo, "Merge lane3 at abc: m7-card-t9m (the slot-2 path)", merge=True)
    base = step0(repo)
    rename(repo)
    code, _out, table = check(repo, base, capsys)
    assert code == 1 and verdicts(table) == ["**LIVE**"]
    assert "the row does not say done, merged or released" in table[0]


def test_pre_log_without_master_subject_is_live(tmp_path, capsys, servbot):
    repo, base = make_repo(tmp_path, ("3", "m7-card-t9m: st05/talk_npcs.c path", "done"))
    rename(repo)
    code, _out, table = check(repo, base, capsys)
    assert code == 1 and verdicts(table) == ["**LIVE**"]


def test_own_lane(tmp_path, capsys, servbot):
    repo, base = make_repo(tmp_path, ("swfix", "m7-namesw1 r1: st05/talk_npcs.c", "done 2026-11-21"))
    servbot.append(task("mml-m7-namesw1-r1", lane="swfix"))   # harden2: clause (i) needs the record's lane to be the row's
    rename(repo)
    code, _out, table = check(repo, base, capsys)
    assert code == 0 and verdicts(table) == ["**own-lane**"]
    assert "clause (i): done, no open fix round" in table[0]


def test_own_lane_current_task_is_not_counted(tmp_path, capsys, servbot):
    # this task's own claim row, named by --task (P2 #6: an explicit task identity), is its licence to rename there
    repo, base = make_repo(tmp_path, ("swfix", "m7-namesw2 r1: st05/talk_npcs.c", "in progress"))
    servbot.append(task("mml-m7-namesw2-r1", "running", lane="swfix"))
    rename(repo)
    code, _out, table = check(repo, base, capsys, "--task", "mml-m7-namesw2-r1")
    assert code == 0 and verdicts(table) == ["**own-lane**"]
    assert "this task's own claim (`--task mml-m7-namesw2-r1`, lane `swfix`)" in table[0]


FIXTASK = "mml-m7-namesw9fix-r1"  # the fix round that relies on clause (iii)


def late_repo(tmp_path, servbot, conflict=False):
    repo, base = make_repo(tmp_path, ROW)
    servbot += [task("mml-m7-families5-r1"), task(FIXTASK, "running", lane="swfix")]
    rename(repo)  # the rename while lane1's claim is live
    if conflict:
        run(repo, "checkout", "-q", "master")
        write(repo, FILE, "void f(void) {\n    func_80031734(1);\n}\n")
        run(repo, "commit", "-q", "-am", "lane1 edits the file")
        run(repo, "checkout", "-q", "swfix")
    master_commit(repo, "Merge lane1 at abc: lane1 families5", merge=True)
    r = subprocess.run(["git", "-C", str(repo), "merge", "-q", "--no-edit", "master"], capture_output=True, text=True)
    if r.returncode:
        run(repo, "checkout", "--ours", "--", FILE)
        run(repo, "add", "-A")
        run(repo, "commit", "-q", "--no-edit")
    return repo, base


def test_late_release_needs_late(tmp_path, capsys, servbot):
    repo, base = late_repo(tmp_path, servbot)
    code, _out, table = check(repo, base, capsys)
    assert code == 1 and verdicts(table) == ["**LIVE**"]
    assert "clause (iii) needs `--late STEP0`" in table[0]
    merge = run(repo, "rev-parse", "HEAD")
    code, out, table = check(repo, base, capsys, "--late", merge, "--base", merge, "--task", FIXTASK)
    assert code == 0, out
    assert verdicts(table) == ["**late-release**"]
    assert f"Step 0 merge {merge[:10]} brings it in, clean in `{FILE}`" in table[0]
    code, _out, table = check(repo, base, capsys, "--late", merge, "--base", merge)  # without --task the merge is bound to no fix round
    assert code == 1 and "clause (iii) needs `--task`" in table[0]


def test_late_release_with_a_conflict_is_live(tmp_path, capsys, servbot):
    repo, base = late_repo(tmp_path, servbot, conflict=True)
    code, _out, table = check(repo, base, capsys, "--late", "HEAD", "--base", "HEAD", "--task", FIXTASK)
    assert code == 1 and verdicts(table) == ["**LIVE**"]
    assert f"CONFLICT in `{FILE}`" in table[0]


def test_late_release_not_merged_in_is_live(tmp_path, capsys, servbot):
    repo, base = make_repo(tmp_path, ROW)
    servbot.append(task("mml-m7-families5-r1"))
    rename(repo)
    master_commit(repo, "Merge lane1 at abc: lane1 families5", merge=True)  # on master, but never merged into swfix
    code, _out, table = check(repo, base, capsys, "--late", "HEAD", "--base", "HEAD", "--task", FIXTASK)
    assert code == 1 and "is not an ancestor of the tip" in table[0]


def test_unclaimed_and_exit_codes(tmp_path, capsys, servbot, monkeypatch):
    repo, base = make_repo(tmp_path)
    rename(repo)
    code, out, table = check(repo, base, capsys)
    assert code == 0 and table == [] and "Unclaimed renamed files" in out
    assert namepreflight.main([f"{base}..HEAD", "--repo", str(repo), "--late", "HEAD"]) == 2
    assert "--late needs --evidence" in capsys.readouterr().out

    def broken():
        raise namepreflight.Error("servbot ls: exit 1: down")

    monkeypatch.setattr(namepreflight, "servbot_tasks", broken)
    repo2, base2 = make_repo(subdir(tmp_path), ROW)
    rename(repo2)
    code, out, _table = check(repo2, base2, capsys)
    assert code == 2 and "servbot ls: exit 1: down" in out


def test_servbot_wrapper_runs_ls_all_json(monkeypatch):
    seen = {}

    class P:
        returncode, stdout, stderr = 0, '[{"id": "mml-x", "state": "done"}]', ""

    def fake_run(cmd, **kw):
        seen["cmd"], seen["env"] = cmd, kw["env"]
        return P()

    monkeypatch.setattr(namepreflight.subprocess, "run", fake_run)
    assert namepreflight.servbot_tasks() == [{"id": "mml-x", "state": "done"}]
    assert seen["cmd"][1:] == ["-m", "servbot", "ls", "--all", "--json"]
    assert seen["env"]["PYTHONPATH"].split(":")[0] == namepreflight.SERVBOT_DIR
    P.stdout = "not json"
    with pytest.raises(namepreflight.Error):
        namepreflight.servbot_tasks()


# ---- m7-claimevid1fix r1: one regression per review finding (P2 #1-#7), then the self-attack cases (S1-S6) ----

def lane_commit(repo, branch, subject, path="docs/lane.txt"):
    """A commit SUBJECT on BRANCH (made from master when new), then back to swfix; returns its sha."""
    have = subprocess.run(["git", "-C", str(repo), "rev-parse", "--verify", "--quiet", branch], capture_output=True).returncode == 0
    run(repo, "checkout", "-q", branch) if have else run(repo, "checkout", "-q", "-b", branch, "master")
    write(repo, path, subject + "\n")
    run(repo, "add", "-A")
    run(repo, "commit", "-q", "-m", subject)
    sha = run(repo, "rev-parse", "HEAD")
    run(repo, "checkout", "-q", "swfix")
    return sha


def merge_into_master(repo, branch, subject):
    run(repo, "checkout", "-q", "master")
    run(repo, "merge", "-q", "--no-ff", "-m", subject, branch)
    run(repo, "checkout", "-q", "swfix")
    return run(repo, "rev-parse", "master")


def test_p2_1_claim_announcement_before_landing_is_live(tmp_path, capsys, servbot):
    # review P2 #1: a first-parent `[docs] Claim ... (m7-X)` announcement on master and a done task, the work still on lane1
    repo, _ = make_repo(tmp_path, ROW)
    servbot.append(task("mml-m7-families5-r1"))
    lane_commit(repo, "lane1", "[sym] m7-families5 r1: three names")
    master_commit(repo, "[docs] Claim st05/talk_npcs.c for m7-families5")
    base = step0(repo)
    rename(repo)
    code, _out, table = check(repo, base, capsys)
    assert code == 1 and verdicts(table) == ["**LIVE**"]
    assert "is not on master" in table[0]
    # the announcement alone (no lane commit anywhere) is no landing either
    repo2, _ = make_repo(subdir(tmp_path), ROW)
    master_commit(repo2, "[docs] Claim st05/talk_npcs.c for m7-families5")
    master_commit(repo2, "[docs] claims: m7-families5 r1 (lane1)")
    base2 = step0(repo2)
    rename(repo2)
    code, _out, table = check(repo2, base2, capsys)
    assert code == 1 and "no landed task commit or merge title names `families5` (announcements do not count)" in table[0]
    # the verdict changes only once the real landing reaches the rename's history
    land = merge_into_master(repo, "lane1", "Merge lane1 at abc: lane1 names")
    base3 = step0(repo)
    rename(repo, old="Pool_take_object", new="Pool_take_obj")
    code, out, table = check(repo, base3, capsys)
    assert code == 0, out
    assert verdicts(table) == ["**released**"] and f"master {land[:10]}" in table[0]


def test_p2_2_open_master_row_is_not_replaced_by_a_closed_one(tmp_path, capsys, servbot):
    # review P2 #2: an unknown old task, two master rows of one lane and scope (done first, in review second), neither at
    # the rename's parent: the open row is the one judged and printed
    repo, base = make_repo(tmp_path)
    rename(repo)
    scope = "m7-oldtask: st05/talk_npcs.c"
    run(repo, "checkout", "-q", "master")
    claims(repo, ("lane1", scope, "done 2026-10-01"), ("lane1", scope, "in review"))
    run(repo, "commit", "-q", "-am", "lane1 rows")
    run(repo, "checkout", "-q", "swfix")
    master_commit(repo, "Merge lane1 at abc: m7-oldtask", merge=True)
    code, out, table = check(repo, base, capsys)
    assert code == 1, out
    assert verdicts(table) == ["**LIVE**"]
    assert "docs/claims.md:6 at master" in table[0] and "does not say done, merged or released" in table[0]


@pytest.mark.parametrize("title", ["Merge lane1: m7-families5-extra", "Merge lane1: families5-2 names",
                                   "Merge lane1: xx-families5", "Merge lane1: m7-families5fix r1"])
def test_p2_3_hyphenated_sibling_is_not_the_task(tmp_path, capsys, servbot, title):
    repo, _ = make_repo(tmp_path, ROW)
    servbot.append(task("mml-m7-families5-r1"))
    master_commit(repo, title, merge=True)
    base = step0(repo)
    rename(repo)
    code, _out, table = check(repo, base, capsys)
    assert code == 1 and verdicts(table) == ["**LIVE**"], title


@pytest.mark.parametrize("title", ["Merge lane1: mml-m7-families5-r1 names", "Merge lane1: m7-families5 r1, names",
                                   "Merge lane1 (families5)"])
def test_p2_3_task_token_spellings_count(tmp_path, capsys, servbot, title):
    repo, _ = make_repo(tmp_path, ROW)
    servbot.append(task("mml-m7-families5-r1"))
    master_commit(repo, title, merge=True)
    base = step0(repo)
    rename(repo)
    code, out, table = check(repo, base, capsys)
    assert code == 0 and verdicts(table) == ["**released**"], out


def test_p2_4_step0_must_be_this_fix_rounds_master_merge(tmp_path, capsys, servbot):
    # review P2 #4: the fix round's Step 0 merge lacks the landing; a later topic merge imports it
    repo, base = make_repo(tmp_path, ROW)
    servbot += [task("mml-m7-families5-r1"), task(FIXTASK, "running", lane="swfix")]
    rename(repo)
    master_commit(repo, "[docs] progress: unrelated")
    step = step0(repo)  # Step 0 of the fix round: master without lane1's landing
    master_commit(repo, "Merge lane1 at abc: lane1 families5", merge=True)
    run(repo, "checkout", "-q", "-b", "topic", "master")
    write(repo, "docs/topic.txt", "t\n")
    run(repo, "add", "-A")
    run(repo, "commit", "-q", "-m", "topic")
    run(repo, "checkout", "-q", "swfix")
    run(repo, "merge", "-q", "--no-ff", "-m", "Merge topic", "topic")
    topic = run(repo, "rev-parse", "HEAD")
    code, _out, table = check(repo, base, capsys, "--late", step, "--base", step, "--task", FIXTASK)
    assert code == 1 and f"{step[:10]} does not bring the landing" in table[0]
    code, _out, table = check(repo, base, capsys, "--late", topic, "--base", topic, "--task", FIXTASK)
    assert code == 1 and f"{topic[:10]} is not a master merge" in table[0]


def test_p2_4_step0_before_the_fix_round_started_is_live(tmp_path, capsys, servbot):
    repo, base = late_repo(tmp_path, servbot)
    servbot[:] = [task("mml-m7-families5-r1"), task(FIXTASK, "running", created=datetime.datetime(2030, 1, 1).timestamp(), lane="swfix")]
    code, _out, table = check(repo, base, capsys, "--late", "HEAD", "--base", "HEAD", "--task", FIXTASK)
    assert code == 1 and f"was committed before `{FIXTASK}` started" in table[0]


@pytest.mark.parametrize("fix", ["mml-m7-families5fix-special-r1", "mml-m7-families5fix-r1", "m7-families5fix2",
                                 "families5fix", "mml-families5fix3-r2", "mml-m7-families5-fix-r1"])
@pytest.mark.parametrize("state", ["queued", "ready", "parked", "failed", "held", "cancelled", "running"])
def test_p2_5_unfinished_fix_round_blocks(tmp_path, capsys, servbot, fix, state):
    repo, _ = make_repo(tmp_path, ROW)
    servbot += [task("mml-m7-families5-r1"), task(fix, state)]
    master_commit(repo, "Merge lane1 at abc: lane1 families5", merge=True)
    base = step0(repo)
    rename(repo)
    code, _out, table = check(repo, base, capsys)
    assert code == 1 and verdicts(table) == ["**LIVE**"]
    assert f"`{fix}` ({state})" in table[0]


@pytest.mark.parametrize("tasks,ok", [
    ([task("mml-m7-namesw1-r1", "running")], False),                             # earlier own task still running
    ([task("mml-m7-namesw1-r1"), task("mml-m7-namesw1fix-r1", "queued")], False),  # done, open fix round
    ([task("mml-m7-namesw1-r1", lane="swfix")], True),                           # done, no fix round: clause (i)
])
def test_p2_6_own_lane_needs_done_and_no_open_fix(tmp_path, capsys, servbot, tasks, ok):
    repo, base = make_repo(tmp_path, ("swfix", "m7-namesw1 r1: st05/talk_npcs.c", "done 2026-11-21"))
    servbot += tasks
    rename(repo)
    code, _out, table = check(repo, base, capsys)
    assert verdicts(table) == (["**own-lane**"] if ok else ["**LIVE**"]) and code == (0 if ok else 1)


def test_fix3_p2_3_open_own_fix_round_as_task_blocks_parent(tmp_path, capsys, servbot):
    # fix3 P2 #3 (updated from fix2): the fix round running now (--task) is an open fix round of its parent, so the
    # parent's own-lane row stays LIVE; the fix round's own claim row keeps the exact current-task exemption
    repo, base = make_repo(tmp_path, ("swfix", "m7-namesw1 r1: st05/talk_npcs.c", "done 2026-11-21"))
    servbot += [task("mml-m7-namesw1-r1"), task("mml-m7-namesw1fix-r1", "running", lane="swfix")]
    rename(repo)
    code, _out, table = check(repo, base, capsys, "--task", "mml-m7-namesw1fix-r1")
    assert code == 1 and verdicts(table) == ["**LIVE**"] and "`mml-m7-namesw1fix-r1` (running)" in table[0]
    repo2, base2 = make_repo(subdir(tmp_path), ("swfix", "m7-namesw1fix r1: st05/talk_npcs.c", "in progress"))
    rename(repo2)
    code, _out, table = check(repo2, base2, capsys, "--task", "mml-m7-namesw1fix-r1")
    assert code == 0 and verdicts(table) == ["**own-lane**"]
    assert "this task's own claim (`--task mml-m7-namesw1fix-r1`, lane `swfix`)" in table[0]


@pytest.mark.parametrize("state", ["not merged; awaiting review", "not done", "unreleased", "done? no",
                                   "merged, awaiting review", "never merged", "released partly", "un-done"])
def test_p2_7_negative_row_status_fails_pre_log(tmp_path, capsys, servbot, state):
    repo, _ = make_repo(tmp_path, ("3", "m7-card-t9m: st05/talk_npcs.c path", state))
    master_commit(repo, "Merge lane3 at abc: m7-card-t9m", merge=True)
    base = step0(repo)
    rename(repo)
    code, _out, table = check(repo, base, capsys)
    assert code == 1 and verdicts(table) == ["**LIVE**"], state


def test_s1_reverted_landing_is_live(tmp_path, capsys, servbot):
    repo, _ = make_repo(tmp_path, ROW)
    servbot.append(task("mml-m7-families5-r1"))
    land = master_commit(repo, "Merge lane1 at abc: lane1 families5", merge=True)
    run(repo, "checkout", "-q", "master")
    run(repo, "revert", "--no-edit", "-m", "1", land)
    run(repo, "checkout", "-q", "swfix")
    base = step0(repo)
    rename(repo)
    code, _out, table = check(repo, base, capsys)
    assert code == 1 and f"{land[:10]} is reverted on master" in table[0]


def test_s2_done_then_reopened(tmp_path, capsys, servbot):
    # done r1, then a new attempt r2 queued (a retry under another spelling of the id): the latest attempt is not done
    repo, _ = make_repo(tmp_path, ROW)
    servbot += [task("mml-families5-r1"), task("mml-m7-families5-r2", "queued")]
    master_commit(repo, "Merge lane1 at abc: lane1 families5", merge=True)
    base = step0(repo)
    rename(repo)
    code, _out, table = check(repo, base, capsys)
    assert code == 1 and "`mml-m7-families5-r2`: queued" in table[0]


def test_s3_lane_merged_straight_into_the_branch(tmp_path, capsys, servbot):
    # merge order: lane1's work reaches swfix straight from lane1 before master has it; master lands it only after the rename
    repo, base = make_repo(tmp_path, ROW)
    servbot.append(task("mml-m7-families5-r1"))
    lane_commit(repo, "lane1", "[sym] m7-families5 r1: names")
    run(repo, "merge", "-q", "--no-ff", "-m", "Merge lane1 (m7-families5)", "lane1")
    rename(repo)
    merge_into_master(repo, "lane1", "Merge lane1 at abc: lane1 families5")
    code, _out, table = check(repo, base, capsys)
    assert code == 1 and verdicts(table) == ["**LIVE**"] and "clause (iii) needs `--late STEP0`" in table[0]


def test_s4_row_edited_closed_later(tmp_path, capsys, servbot):
    # an old (pre-log) row open at the rename's parent, edited to done on master afterwards: the parent's state counts
    repo, base = make_repo(tmp_path, ("3", "m7-card-t9m: st05/talk_npcs.c path", "in review"))
    rename(repo)
    run(repo, "checkout", "-q", "master")
    claims(repo, ("3", "m7-card-t9m: st05/talk_npcs.c path", "done 2026-11-22"))
    run(repo, "commit", "-q", "-am", "row edited")
    run(repo, "checkout", "-q", "swfix")
    master_commit(repo, "Merge lane3 at abc: m7-card-t9m", merge=True)
    code, _out, table = check(repo, base, capsys)
    assert code == 1 and verdicts(table) == ["**LIVE**"]


def test_s5_a_task_commit_left_off_master(tmp_path, capsys, servbot):
    # a merge title names the task, but a later commit of the task sits on lane1 unmerged: the work is not all on master
    repo, _ = make_repo(tmp_path, ROW)
    servbot.append(task("mml-m7-families5-r1"))
    lane_commit(repo, "lane1", "[sym] m7-families5 r1: first names")
    merge_into_master(repo, "lane1", "Merge lane1 at abc: lane1 families5")
    late = lane_commit(repo, "lane1", "[sym] m7-families5 r1: last names", path="docs/lane2.txt")
    base = step0(repo)
    rename(repo)
    code, _out, table = check(repo, base, capsys)
    assert code == 1 and f"the task's commit {late[:10]}" in table[0]


def test_s6_only_a_fix_rounds_merge_on_master(tmp_path, capsys, servbot):
    # the fix round's work merged (`families5fix`), the task itself never: no subject names `families5` as a whole token
    repo, _ = make_repo(tmp_path, ROW)
    servbot += [task("mml-m7-families5-r1"), task("mml-m7-families5fix-r1")]
    master_commit(repo, "Merge lane1 at abc: m7-families5fix r1", merge=True, work="[sym] m7-families5fix r1: names")
    base = step0(repo)
    rename(repo)
    code, _out, table = check(repo, base, capsys)
    assert code == 1 and verdicts(table) == ["**LIVE**"]


# --- m7-claimevid1fix2: the round-2 review's five P2s (each reproduces the reviewer's probe) and five self-attack probes ---

def dated(monkeypatch, day):
    """Commits made from here on carry committer and author date DAY (YYYY-MM-DD), or the real time with None."""
    for var in ("GIT_COMMITTER_DATE", "GIT_AUTHOR_DATE"):
        if day:
            monkeypatch.setenv(var, f"{day}T12:00:00")
        else:
            monkeypatch.delenv(var, raising=False)


def test_fix2_p2_1_a_later_master_merge_is_not_step0(tmp_path, capsys, servbot):
    # the fix round's first master merge S1 lacks the landing; its second master merge S2 brings it in cleanly
    repo, base = make_repo(tmp_path, ROW)
    servbot += [task("mml-m7-families5-r1"), task(FIXTASK, "running", lane="swfix")]
    rename(repo)
    master_commit(repo, "[docs] progress: unrelated")
    s1 = step0(repo)
    master_commit(repo, "Merge lane1 at abc: lane1 families5", merge=True)
    s2 = step0(repo)
    code, _out, table = check(repo, base, capsys, "--late", s2, "--base", s2, "--task", FIXTASK)
    assert code == 1 and verdicts(table) == ["**LIVE**"]
    assert f"{s2[:10]} is not `{FIXTASK}`'s Step 0 merge: its first master merge since it started is {s1[:10]}" in table[0]
    code, _out, table = check(repo, base, capsys, "--late", s1, "--base", s1, "--task", FIXTASK)
    assert code == 1 and f"{s1[:10]} does not bring the landing" in table[0]


def test_fix2_p2_2_imported_task_work_is_not_the_lanes_own(tmp_path, capsys, servbot):
    # an unrelated early master merge mentions m7-families5; the rename follows; the real m7-families5 work lands on master
    # and enters the lane only after the rename: never `released` on the early merge
    repo, _ = make_repo(tmp_path, ROW)
    servbot.append(task("mml-m7-families5-r1"))
    master_commit(repo, "Merge lane3 at abc: lane3 notes (see m7-families5)", merge=True)
    base = step0(repo)
    rename(repo)
    lane_commit(repo, "lane1", "[sym] m7-families5 r1: names")
    land = merge_into_master(repo, "lane1", "Merge lane1 at def: lane1 names")
    step0(repo)
    code, _out, table = check(repo, base, capsys)
    assert code == 1 and verdicts(table) == ["**LIVE**"]
    assert f"master {land[:10]}" in table[0] and "clause (iii) needs `--late STEP0`" in table[0]


def test_fix2_p2_2_task_commit_straight_on_master_lands(tmp_path, capsys, servbot):
    # the brief's first-parent landing case: the task's own commit made straight on master's first-parent line
    repo, _ = make_repo(tmp_path, ROW)
    servbot.append(task("mml-m7-families5-r1"))
    sha = master_commit(repo, "[sym] m7-families5 r1: names")
    base = step0(repo)
    rename(repo)
    code, out, table = check(repo, base, capsys)
    assert code == 0, out
    assert verdicts(table) == ["**released**"] and f"master {sha[:10]}" in table[0]


def test_fix2_p2_3_another_lanes_fix_round_as_task_still_blocks(tmp_path, capsys, servbot):
    # the other lane's base task done and landed, its fix round running: naming that fix round as --task clears nothing
    repo, _ = make_repo(tmp_path, ROW)
    fix = "mml-m7-families5fix-r1"
    servbot += [task("mml-m7-families5-r1", lane="lane1"), task(fix, "running", lane="lane1")]
    master_commit(repo, "Merge lane1 at abc: lane1 families5", merge=True)
    base = step0(repo)
    rename(repo)
    for extra in ((), ("--task", fix)):
        code, _out, table = check(repo, base, capsys, *extra)
        assert code == 1 and verdicts(table) == ["**LIVE**"], extra
        assert f"`{fix}` (running)" in table[0]


def test_fix2_p2_3_open_fix_blocks_pre_log(tmp_path, capsys, servbot):
    # no base task record, an affirmatively closed old row, a running fix round of it: never pre-log
    repo, _ = make_repo(tmp_path, ("3", "m7-card-t9m: st05/talk_npcs.c path", "done 2026-10-11 (merged)"))
    servbot.append(task("mml-m7-card-t9mfix-r1", "running", lane="lane3"))
    master_commit(repo, "Merge lane3 at abc: m7-card-t9m (the slot-2 path)", merge=True)
    base = step0(repo)
    rename(repo)
    for extra in ((), ("--task", "mml-m7-card-t9mfix-r1")):
        code, _out, table = check(repo, base, capsys, *extra)
        assert code == 1 and verdicts(table) == ["**LIVE**"], extra
        assert "`mml-m7-card-t9mfix-r1` (running)" in table[0] and "clause (ii) not met: an open fix round" in table[0]


@pytest.mark.parametrize("r1,ok", [("running", False), ("queued", False), ("done", True)])
def test_fix2_p2_4_later_attempt_gets_no_exemption_for_r1(tmp_path, capsys, servbot, r1, ok):
    repo, base = make_repo(tmp_path, ("swfix", "m7-namesw1 r1: st05/talk_npcs.c", "in progress"))
    servbot += [task("mml-m7-namesw1-r1", r1, lane="swfix"), task("mml-m7-namesw1-r2", "running", lane="swfix")]
    rename(repo)
    code, _out, table = check(repo, base, capsys, "--task", "mml-m7-namesw1-r2")
    assert verdicts(table) == (["**own-lane**"] if ok else ["**LIVE**"]) and code == (0 if ok else 1)
    assert "this task's own claim" not in table[0]
    if ok:
        assert "clause (i): done, no open fix round" in table[0]


@pytest.mark.parametrize("state", ["done 2026-11-20", "merged 2026-10-30", "released 2026-10-23"])
def test_fix2_p2_5_row_dated_after_the_log_is_not_pre_log(tmp_path, capsys, servbot, state):
    repo, _ = make_repo(tmp_path, ("3", "m7-card-t9m: st05/talk_npcs.c path", state))
    master_commit(repo, "Merge lane3 at abc: m7-card-t9m", merge=True)
    base = step0(repo)
    rename(repo)
    code, _out, table = check(repo, base, capsys)
    assert code == 1 and verdicts(table) == ["**LIVE**"], state
    assert "on or after the queue log start 2026-10-23" in table[0]


@pytest.mark.parametrize("state", ["done (in review)", "done 2026-10-11 (in review)", "merged (open fix)",
                                   "done; running", "released (queued fix round)"])
def test_fix2_p2_5_qualified_done_is_not_pre_log(tmp_path, capsys, servbot, state):
    repo, _ = make_repo(tmp_path, ("3", "m7-card-t9m: st05/talk_npcs.c path", state))
    master_commit(repo, "Merge lane3 at abc: m7-card-t9m", merge=True)
    base = step0(repo)
    rename(repo)
    code, _out, table = check(repo, base, capsys)
    assert code == 1 and verdicts(table) == ["**LIVE**"], state


def test_fix2_p2_5_missing_queue_record_is_no_proof(tmp_path, capsys, servbot, monkeypatch):
    # an undated closed row and an unknown task: a recent master subject proves nothing, an old one does
    repo, _ = make_repo(tmp_path, ("3", "m7-card-t9m: st05/talk_npcs.c path", "merged"))
    master_commit(repo, "Merge lane3 at abc: m7-card-t9m", merge=True)
    base = step0(repo)
    rename(repo)
    code, _out, table = check(repo, base, capsys)
    assert code == 1 and verdicts(table) == ["**LIVE**"] and "no proof the task predates 2026-10-23" in table[0]
    repo2, _ = make_repo(subdir(tmp_path), ("3", "m7-card-t9m: st05/talk_npcs.c path", "merged"))
    dated(monkeypatch, "2026-10-10")
    old = master_commit(repo2, "Merge lane3 at abc: m7-card-t9m", merge=True)
    dated(monkeypatch, None)
    base2 = step0(repo2)
    rename(repo2)
    code, out, table = check(repo2, base2, capsys)
    assert code == 0, out
    assert verdicts(table) == ["**pre-log**"] and f"the first master subject naming it, {old[:10]} 2026-10-10" in table[0]


def test_fix2_sa1_merge_order_step0_before_start_or_without_landing(tmp_path, capsys, servbot, monkeypatch):
    # self-attack (merge order): S1, dated before the fix round started, brings the landing in; the fix round's own Step 0
    # S2 then brings nothing new. Neither clears clause (iii).
    repo, base = make_repo(tmp_path, ROW)
    servbot += [task("mml-m7-families5-r1"), task(FIXTASK, "running", lane="swfix")]
    rename(repo)
    master_commit(repo, "Merge lane1 at abc: lane1 families5", merge=True)
    dated(monkeypatch, "2026-11-19")
    s1 = step0(repo)
    dated(monkeypatch, None)
    master_commit(repo, "[docs] progress: later")
    s2 = step0(repo)
    code, _out, table = check(repo, base, capsys, "--late", s1, "--base", s1, "--task", FIXTASK)
    assert code == 1 and f"{s1[:10]} was committed before `{FIXTASK}` started" in table[0]
    code, _out, table = check(repo, base, capsys, "--late", s2, "--base", s2, "--task", FIXTASK)
    assert code == 1 and f"{s2[:10]} does not bring the landing" in table[0]


@pytest.mark.parametrize("r1,cur,want", [("done", "mml-m7-namesw1-r2", "**own-lane**"),
                                         ("running", "mml-m7-namesw1-r2", "**LIVE**"),
                                         ("running", "mml-m7-namesw1-r1", "**own-lane**")])
def test_fix2_sa2_attempts_unnumbered_row_is_r1(tmp_path, capsys, servbot, r1, cur, want):
    # self-attack (attempts): a row without an attempt is r1's; r2 running now gets no exemption for it
    repo, base = make_repo(tmp_path, ("swfix", "m7-namesw1: st05/talk_npcs.c", "in progress"))
    servbot += [task("mml-m7-namesw1-r1", r1, lane="swfix"), task("mml-m7-namesw1-r2", "running", lane="swfix")]
    rename(repo)
    _code, _out, table = check(repo, base, capsys, "--task", cur)
    assert verdicts(table) == [want]
    assert ("this task's own claim" in table[0]) == (cur.endswith("-r1"))


def test_fix2_sa3_fix_round_spellings_and_lane(tmp_path, capsys, servbot):
    # self-attack (fix-round spellings): a hyphenated fix id of another lane's task, given as --task with lane swfix,
    # still blocks the cross-lane row; an own-lane fix round that Servbot puts in another lane is no exemption either
    repo, _ = make_repo(tmp_path, ROW)
    fix = "mml-m7-families5-fix-r1"
    servbot += [task("mml-m7-families5-r1"), task(fix, "running", lane="swfix")]
    master_commit(repo, "Merge lane1 at abc: lane1 families5", merge=True)
    base = step0(repo)
    rename(repo)
    code, _out, table = check(repo, base, capsys, "--task", fix)
    assert code == 1 and verdicts(table) == ["**LIVE**"] and f"`{fix}` (running)" in table[0]
    repo2, base2 = make_repo(subdir(tmp_path), ("swfix", "m7-namesw1 r1: st05/talk_npcs.c", "done 2026-11-21"))
    servbot[:] = [task("mml-m7-namesw1-r1"), task("mml-m7-namesw1fix-r1", "running", lane="lane3")]
    rename(repo2)
    code, _out, table = check(repo2, base2, capsys, "--task", "mml-m7-namesw1fix-r1")
    assert code == 1 and verdicts(table) == ["**LIVE**"] and "`mml-m7-namesw1fix-r1` (running)" in table[0]


@pytest.mark.parametrize("scope,state,want", [
    ("m7-card-t9m: st05/talk_npcs.c path", "done 2026-10-22 (merged)", "**pre-log**"),
    ("m7-card-t9m: st05/talk_npcs.c path", "done 2026-10-23 (merged)", "**LIVE**"),
    ("m7-card-t9m 2026-10-30: st05/talk_npcs.c path", "done 2026-10-11", "**LIVE**"),
])
def test_fix2_sa4_dates_at_the_boundary(tmp_path, capsys, servbot, scope, state, want):
    # self-attack (dates at the boundary): the day before the queue log is pre-log, the day itself and any later date
    # in the row (scope too) are not
    repo, _ = make_repo(tmp_path, ("3", scope, state))
    master_commit(repo, "Merge lane3 at abc: m7-card-t9m", merge=True)
    base = step0(repo)
    rename(repo)
    _code, _out, table = check(repo, base, capsys)
    assert verdicts(table) == [want], (scope, state)


def test_fix2_sa5_imported_commit_off_master_still_counts(tmp_path, capsys, servbot):
    # self-attack (imported commits): the task's first commit landed on master; a later one reached swfix straight from
    # lane1 (inside BASE..TIP) and never master. It stays the task's work, so the work is not all on master.
    repo, _ = make_repo(tmp_path, ROW)
    servbot.append(task("mml-m7-families5-r1"))
    lane_commit(repo, "lane1", "[sym] m7-families5 r1: first names")
    merge_into_master(repo, "lane1", "Merge lane1 at abc: lane1 families5")
    base = step0(repo)
    late = lane_commit(repo, "lane1", "[sym] m7-families5 r1: last names", path="docs/lane2.txt")
    run(repo, "merge", "-q", "--no-ff", "-m", "Merge lane1 (m7-families5)", "lane1")
    rename(repo)
    code, _out, table = check(repo, base, capsys)
    assert code == 1 and verdicts(table) == ["**LIVE**"] and f"the task's commit {late[:10]}" in table[0]


# --- m7-claimevid1fix3: the round-3 review's four P2s (each the reviewer's probe), missing data per verdict, self-attack ---

def bare_task_record(tid, state, lane, **kw):
    """A Servbot record with only the fields given (no created/started unless passed)."""
    return {"id": tid, "state": state, "lane": lane, "of": None, **kw}


def test_fix3_p2_1_step0_is_exactly_base(tmp_path, capsys, servbot):
    # the reviewer's probe: S1 (the fix round's first master merge, after it started) is BASE, the rename follows, S2 brings
    # the landing in. S2 never counts as Step 0, and --late needs --base.
    repo, _ = make_repo(tmp_path, ROW)
    servbot += [task("mml-m7-families5-r1"), task(FIXTASK, "running", lane="swfix")]
    lane_commit(repo, "swfix", "[docs] lane notes")  # the lane has moved on, so S1 is a real merge
    master_commit(repo, "[docs] progress: unrelated")
    s1 = step0(repo)
    rename(repo)
    master_commit(repo, "Merge lane1 at abc: lane1 families5", merge=True)
    s2 = step0(repo)
    code, out, _t = check(repo, s1, capsys, "--late", s2, "--task", FIXTASK)
    assert code == 2 and "--late needs --base" in out
    code, _out, table = check(repo, s1, capsys, "--late", s2, "--base", s1, "--task", FIXTASK)
    assert code == 1 and verdicts(table) == ["**LIVE**"]
    assert f"`--late` {s2[:10]} is not `--base` {s1[:10]}" in table[0]
    code, _out, table = check(repo, s1, capsys, "--late", s2, "--base", s2, "--task", FIXTASK)
    assert code == 1 and verdicts(table) == ["**LIVE**"]
    assert f"its first master merge since it started is {s1[:10]}" in table[0]
    code, _out, table = check(repo, s1, capsys, "--late", s1, "--base", s1, "--task", FIXTASK)
    assert code == 1 and verdicts(table) == ["**LIVE**"]


def test_fix3_p2_2_task_attempt_unknown_to_servbot_never_matches(tmp_path, capsys, servbot):
    # the reviewer's first probe: a running r1 claim, `--task ...-r2` when only r1 exists
    repo, base = make_repo(tmp_path, ("swfix", "m7-namesw1 r1: st05/talk_npcs.c", "in progress"))
    servbot.append(task("mml-m7-namesw1-r1", "running", lane="swfix"))
    rename(repo)
    code, _out, table = check(repo, base, capsys, "--task", "mml-m7-namesw1-r2")
    assert code == 1 and verdicts(table) == ["**LIVE**"] and "this task's own claim" not in table[0]


def test_fix3_p2_2_row_attempt_judged_not_the_latest(tmp_path, capsys, servbot):
    # the reviewer's second probe: r1 running, r2 done, an unrelated current task: the r1 row is r1's, still running
    repo, base = make_repo(tmp_path, ("swfix", "m7-namesw1 r1: st05/talk_npcs.c", "in progress"))
    servbot += [task("mml-m7-namesw1-r1", "running", lane="swfix"), task("mml-m7-namesw1-r2", lane="swfix"),
                task("mml-m7-other-r1", "running", lane="swfix")]
    rename(repo)
    for extra in ((), ("--task", "mml-m7-other-r1")):
        code, _out, table = check(repo, base, capsys, *extra)
        assert code == 1 and verdicts(table) == ["**LIVE**"], extra
        assert "servbot `mml-m7-namesw1-r1`: running" in table[0] and "mml-m7-namesw1-r2`: done" not in table[0]


@pytest.mark.parametrize("created", ["missing", None, 0, ""])
def test_fix3_p2_4_unknown_creation_time_is_no_pre_log(tmp_path, capsys, servbot, created):
    # the reviewer's probe: a running cross-lane task without `created`, an undated done row, a recent master landing
    repo, _ = make_repo(tmp_path, ("lane1", "m7-families5 r1: st05/talk_npcs.c", "done"))
    rec = bare_task_record("mml-m7-families5-r1", "running", "lane1")
    if created != "missing":
        rec["created"] = created
    servbot.append(rec)
    master_commit(repo, "Merge lane1 at abc: lane1 families5", merge=True)
    base = step0(repo)
    rename(repo)
    code, _out, table = check(repo, base, capsys)
    assert code == 1 and verdicts(table) == ["**LIVE**"] and "pre-log" not in verdicts(table)[0]


# missing data on each verdict path: always LIVE

def test_fix3_missing_own_lane_exemption_lane_absent(tmp_path, capsys, servbot):
    repo, base = make_repo(tmp_path, ("swfix", "m7-namesw2 r1: st05/talk_npcs.c", "in progress"))
    servbot.append(bare_task_record("mml-m7-namesw2-r1", "running", None, created=NEW))
    rename(repo)
    code, _out, table = check(repo, base, capsys, "--task", "mml-m7-namesw2-r1")
    assert code == 1 and verdicts(table) == ["**LIVE**"] and "this task's own claim" not in table[0]


@pytest.mark.parametrize("tasks", [[], [bare_task_record("mml-m7-namesw1-r1", None, "swfix", created=NEW)]])
def test_fix3_missing_clause_i_record_or_state(tmp_path, capsys, servbot, tasks):
    repo, base = make_repo(tmp_path, ("swfix", "m7-namesw1 r1: st05/talk_npcs.c", "done 2026-11-21"))
    servbot += tasks
    rename(repo)
    code, _out, table = check(repo, base, capsys)
    assert code == 1 and verdicts(table) == ["**LIVE**"]


def test_fix3_missing_released_state(tmp_path, capsys, servbot):
    repo, _ = make_repo(tmp_path, ROW)
    servbot.append(bare_task_record("mml-m7-families5-r1", None, "lane1", created=NEW))
    master_commit(repo, "Merge lane1 at abc: lane1 families5", merge=True)
    base = step0(repo)
    rename(repo)
    code, _out, table = check(repo, base, capsys)
    assert code == 1 and verdicts(table) == ["**LIVE**"]


def test_fix3_missing_pre_log_age(tmp_path, capsys, servbot):
    # no Servbot record, an undated closed row, no master subject at all: no proof of age
    repo, _ = make_repo(tmp_path, ("3", "m7-card-t9m: st05/talk_npcs.c path", "merged"))
    base = step0(repo)
    rename(repo)
    code, _out, table = check(repo, base, capsys)
    assert code == 1 and verdicts(table) == ["**LIVE**"]


def test_fix3_missing_late_release_start(tmp_path, capsys, servbot):
    repo, base = late_repo(tmp_path, servbot)
    servbot[:] = [task("mml-m7-families5-r1"), bare_task_record(FIXTASK, "running", "swfix")]
    code, _out, table = check(repo, base, capsys, "--late", "HEAD", "--base", "HEAD", "--task", FIXTASK)
    assert code == 1 and verdicts(table) == ["**LIVE**"] and "no valid start time" in table[0]


# self-attack probes

def test_fix3_sa1_base_off_the_lane_line(tmp_path, capsys, servbot):
    repo, base = late_repo(tmp_path, servbot)
    m = run(repo, "rev-parse", "master")
    code, _out, table = check(repo, base, capsys, "--late", m, "--base", m, "--task", FIXTASK)
    assert code == 1 and f"{m[:10]} is not on the lane's first-parent line" in table[0]
    code, _out, table = check(repo, base, capsys, "--late", "HEAD", "--base", "nosuchref", "--task", FIXTASK)
    assert code == 1 and "`--base nosuchref` is not a commit" in table[0]


@pytest.mark.parametrize("spelling", ["mml-m7-namesw2", "m7-namesw2 r1", "m7-namesw2-r1", "namesw2"])
def test_fix3_sa2_task_spellings_are_not_the_id(tmp_path, capsys, servbot, spelling):
    repo, base = make_repo(tmp_path, ("swfix", "m7-namesw2 r1: st05/talk_npcs.c", "in progress"))
    servbot.append(task("mml-m7-namesw2-r1", "running", lane="swfix"))
    rename(repo)
    code, _out, table = check(repo, base, capsys, "--task", spelling)
    assert code == 1 and verdicts(table) == ["**LIVE**"], spelling


@pytest.mark.parametrize("second", ["running", "done"])
def test_fix3_sa3_two_records_of_the_rows_attempt(tmp_path, capsys, servbot, second):
    repo, base = make_repo(tmp_path, ("swfix", "m7-namesw1 r1: st05/talk_npcs.c", "done 2026-11-21"))
    servbot += [task("mml-m7-namesw1-r1", lane="swfix"), task("m7-namesw1", second, lane="swfix")]
    rename(repo)
    code, _out, table = check(repo, base, capsys)
    assert code == 1 and verdicts(table) == ["**LIVE**"] and "ambiguous" in table[0]


@pytest.mark.parametrize("created", ["2026-10-10", True, -5, float("nan"), float("-inf")])
def test_fix3_sa4_malformed_creation_time(tmp_path, capsys, servbot, created):
    # a done task whose landing reached the lane only after the rename; a malformed `created` proves no age
    repo, _ = make_repo(tmp_path, ("lane1", "m7-families5 r1: st05/talk_npcs.c", "done 2026-10-11"))
    rec = bare_task_record("mml-m7-families5-r1", "done", "lane1", created=created)
    servbot.append(rec)
    base = step0(repo)
    rename(repo)
    master_commit(repo, "Merge lane1 at abc: lane1 families5", merge=True)
    step0(repo)
    code, _out, table = check(repo, base, capsys)
    assert code == 1 and verdicts(table) == ["**LIVE**"], created


def test_fix3_sa5_a_review_record_is_no_task(tmp_path, capsys, servbot):
    repo, base = late_repo(tmp_path, servbot)
    rid = FIXTASK + "-review"
    servbot[:] = [task("mml-m7-families5-r1"), task(rid, "running", of=FIXTASK, lane="swfix")]
    code, _out, table = check(repo, base, capsys, "--late", "HEAD", "--base", "HEAD", "--task", rid)
    assert code == 1 and verdicts(table) == ["**LIVE**"] and "clause (iii) needs `--task`" in table[0]


# --- m7-harden2: carried row 6 (claimevid1fix3 review round 4; ruling 22: advisory) ---------------------------------------------

def test_harden2_row6_1_exact_task_with_a_second_record_of_its_attempt(tmp_path, capsys, servbot):
    """Row 6 #1 (review P2 #1): `mml-m7-example-r1` running and the alias `m7-example` done: the exact running id as --task
    gave own-lane. Two records of the row's attempt are ambiguous before the exemption."""
    repo, base = make_repo(tmp_path, ("swfix", "m7-namesw1 r1: st05/talk_npcs.c", "in progress"))
    servbot += [task("mml-m7-namesw1-r1", "running", lane="swfix"), task("m7-namesw1", "done", created=NEW + 99, lane="swfix")]
    rename(repo)
    code, _out, table = check(repo, base, capsys, "--task", "mml-m7-namesw1-r1")
    assert code == 1 and verdicts(table) == ["**LIVE**"] and "ambiguous" in table[0], table


def test_harden2_row6_1_cross_lane_release_with_conflicting_records(tmp_path, capsys, servbot):
    """Row 6 #1: a cross-lane row whose master landing preceded the rename, with a running and a done record of r1: the
    newest record was taken and the row was `released`. The attempt used as evidence must be one record."""
    repo, base = make_repo(tmp_path, ROW)
    master_commit(repo, "Merge lane1 at abc: lane1 families5", merge=True)
    base = step0(repo)
    rename(repo)
    servbot += [task("mml-m7-families5-r1", "running", lane="lane1"), task("m7-families5", "done", created=NEW + 99, lane="lane1")]
    code, _out, table = check(repo, base, capsys)
    assert code == 1 and verdicts(table) == ["**LIVE**"] and "ambiguous" in table[0], table
    servbot[:] = [task("mml-m7-families5-r1", "done", lane="lane1")]
    code, _out, table = check(repo, base, capsys)
    assert verdicts(table) == ["**released**"], table                 # one record: released as before


def test_harden2_row6_2_a_queued_fix_round_without_a_start(tmp_path, capsys, servbot):
    """Row 6 #2 (review P2 #2): a fix round with a valid `created` and no `started` took a merge made after its creation as
    its Step 0. A creation time is no start: LIVE."""
    repo, base = late_repo(tmp_path, servbot)
    rec = bare_task_record(FIXTASK, "queued", "swfix", created=NEW)
    servbot[:] = [task("mml-m7-families5-r1"), rec]
    code, _out, table = check(repo, base, capsys, "--late", "HEAD", "--base", "HEAD", "--task", FIXTASK)
    assert code == 1 and verdicts(table) == ["**LIVE**"] and "no valid start time" in table[0], table


@pytest.mark.parametrize("lane", ["lane1", None])
def test_harden2_row6_3_clause_i_record_of_another_lane(tmp_path, capsys, servbot, lane):
    """Row 6 #3 (review P2 #3): a swfix r1 row and a unique done r1 record of lane1 gave own-lane. A record of another lane,
    or of no lane, is no proof of this lane's row: LIVE."""
    repo, base = make_repo(tmp_path, ("swfix", "m7-namesw1 r1: st05/talk_npcs.c", "done 2026-11-21"))
    servbot.append(task("mml-m7-namesw1-r1", lane=lane))
    rename(repo)
    code, _out, table = check(repo, base, capsys)
    assert code == 1 and verdicts(table) == ["**LIVE**"] and f"for lane `{lane}`, not the row's lane" in table[0], table


@pytest.mark.parametrize("created", [("1e20", 1e20), ("mixed", "2026-10-10")])
def test_harden2_row6_4_malformed_creation_times_give_live(tmp_path, capsys, servbot, created):
    """Row 6 #4 (review P2 #4): r1 records with a numeric and a string `created` raised TypeError in the sort; a finite
    `created=1e20` raised OverflowError formatting the citation. Neither aborts: LIVE."""
    name, value = created
    repo, base = make_repo(tmp_path, ("swfix", "m7-namesw1 r1: st05/talk_npcs.c", "done 2026-11-21"))
    recs = [task("mml-m7-namesw1-r1", lane="swfix")]
    recs[0]["created"] = value
    if name == "mixed":
        recs.append(task("m7-namesw1", lane="swfix"))
    servbot += recs
    rename(repo)
    code, _out, table = check(repo, base, capsys)
    assert code == 1 and verdicts(table) == ["**LIVE**"], table
    if name == "1e20":                                                # the lone record stays a record; its time is unknown
        assert "created ?" in table[0], table


def test_harden2_row6_5_help_and_advisory_header(tmp_path, capsys, servbot):
    """Row 6 P3 (:1032): the --task help described the superseded fix-round exemption; ruling 22: the --evidence header
    says the output is advisory (the plain run's header is unchanged, so reportlint's paste check still reads it)."""
    with pytest.raises(SystemExit):
        namepreflight.main(["--help"])
    helptext = " ".join(capsys.readouterr().out.split())
    assert "it is no open fix round of its parent" not in helptext
    assert "an open fix round still blocks its parent's row, also when it is --task" in helptext
    repo, base = make_repo(tmp_path, ("swfix", "m7-namesw1 r1: st05/talk_npcs.c", "done 2026-11-21"))
    rename(repo)
    _code, out, _table = check(repo, base, capsys)
    head = next(x for x in out.splitlines() if x.startswith("## namepreflight "))
    assert "(lane swfix, master master) -- advisory evidence (ruling 22)" in head, head
    namepreflight.main([f"{base}..HEAD", "--repo", str(repo), "--lane", "swfix"])
    plain = next(x for x in capsys.readouterr().out.splitlines() if x.startswith("## namepreflight "))
    assert plain.endswith("(lane swfix, master master)"), plain


# --- m7-harden3: carried row 1 #2 (2026-11-22 21:40, m7-harden2 review P2 #2; advisory, ruling 22) -----------------------------
@pytest.mark.parametrize("created", ["bad", None, "missing"])
def test_harden3_row1_2_exact_task_with_a_malformed_creation_time(tmp_path, capsys, servbot, created):
    """Carried row 1 #2: a unique same-lane running record for the exact `--task` with `created="bad"` gave own-lane: the
    exemption ran before the creation-time check. The record is validated before the exemption: LIVE."""
    repo, base = make_repo(tmp_path, ("swfix", "m7-namesw2 r1: st05/talk_npcs.c", "in progress"))
    rec = task("mml-m7-namesw2-r1", "running", lane="swfix")
    if created == "missing":
        del rec["created"]
    else:
        rec["created"] = created
    servbot.append(rec)
    rename(repo)
    code, _out, table = check(repo, base, capsys, "--task", "mml-m7-namesw2-r1")
    assert code == 1 and verdicts(table) == ["**LIVE**"] and "no valid creation time" in table[0], table


def test_harden3_row1_2_an_oversized_integer_time_is_unknown(tmp_path, capsys, servbot):
    """Carried row 1 #2: valid_ts(10**400) raised OverflowError (math.isfinite converts to float before the bounds check). The
    bounds come first; a queue record with such a time is a record with an unknown time, never an abort."""
    assert namepreflight.valid_ts(10 ** 400) is False and namepreflight.valid_ts(-(10 ** 400)) is False
    assert namepreflight.ts_key(10 ** 400) == 0.0 and namepreflight.when(10 ** 400) == "?"
    repo, base = make_repo(tmp_path, ("swfix", "m7-namesw1 r1: st05/talk_npcs.c", "done 2026-11-21"))
    rec = task("mml-m7-namesw1-r1", lane="swfix")
    rec["created"] = 10 ** 400
    servbot.append(rec)
    rename(repo)
    code, _out, table = check(repo, base, capsys)
    assert code == 1 and verdicts(table) == ["**LIVE**"] and "created ?" in table[0], table


@pytest.mark.parametrize("created", ["bad", None, 10 ** 400], ids=["bad", "none", "huge"])
def test_harden3_row1_2_clause_iii_binds_only_a_valid_current_record(tmp_path, capsys, servbot, created):
    """Carried row 1 #2: binding clause (iii) to `--task` checked only its start time; the same record validation applies there."""
    repo, base = late_repo(tmp_path, servbot)
    rec = task(FIXTASK, "running", lane="swfix")
    rec["created"] = created
    servbot[:] = [task("mml-m7-families5-r1"), rec]
    code, _out, table = check(repo, base, capsys, "--late", "HEAD", "--base", "HEAD", "--task", FIXTASK)
    assert code == 1 and verdicts(table) == ["**LIVE**"] and "no valid creation time" in table[0], table


# --- m7-harden3: carried row 3 (ruling 23 as clarified 2026-11-22 21:35; advisory, ruling 22) ---------------------------------
def r23(tmp_path, servbot, recs, row=ROW, on_master=None):
    """A rename into a file `row` claims, with Servbot RECS and, when ON_MASTER, a master merge titled with it before BASE."""
    repo, base = make_repo(tmp_path, row)
    if on_master:
        master_commit(repo, on_master, merge=True)
        base = step0(repo)
    rename(repo)
    servbot += recs
    return repo, base


@pytest.mark.parametrize("state", ["queued", "running"])
def test_harden3_row3_queued_or_running_now_is_live(tmp_path, capsys, servbot, state):
    """Row 3: live means queued or running now (m7-harden4 row 1: only those two states)."""
    repo, base = r23(tmp_path, servbot, [task("mml-m7-families5-r1", state, lane="lane1")],
                     on_master="Merge lane1 at abc: lane1 families5")
    code, _out, table = check(repo, base, capsys, rule="23")
    assert code == 1 and verdicts(table) == ["**LIVE**"] and "live: `mml-m7-families5-r1` is" in table[0], table


@pytest.mark.parametrize("state", ["done", "failed", "cancelled"])
def test_harden3_row3_an_ended_task_with_no_open_fix_is_historical(tmp_path, capsys, servbot, state):
    """Row 3: a task that is not queued or running, with no open fix round and no unmerged CHANGES review, is historical: it
    needs no release evidence (not even a master landing: the base rule's `done but not on master` is no longer LIVE)."""
    repo, base = r23(tmp_path, servbot, [task("mml-m7-families5-r1", state, lane="lane1")])
    code, out, table = check(repo, base, capsys, rule="23")
    assert code == 0 and verdicts(table) == ["**historical**"], table
    assert "live test: ruling 23" in out and out.strip().splitlines()[-1].endswith("1 historical)"), out


def test_harden3_row3_a_task_absent_from_servbot_is_historical(tmp_path, capsys, servbot):
    """Row 3 (clarification 1): a claim row whose task id is absent from `servbot ls --all` is from before the queue."""
    repo, base = r23(tmp_path, servbot, [task("mml-m7-other-r1", "running", lane="lane1")])
    code, _out, table = check(repo, base, capsys, rule="23")
    assert code == 0 and verdicts(table) == ["**historical**"] and "a task from before the queue" in table[0], table


@pytest.mark.parametrize("fix", ["mml-m7-families5fix-r1", "mml-m7-families5fix2-r1", "m7-families5-fix"])
def test_harden3_row3_an_open_fix_round_is_live(tmp_path, capsys, servbot, fix):
    """Row 3 (clarification 2): a fix task of its id family queued or running now keeps the row live, merged or not."""
    repo, base = r23(tmp_path, servbot, [task("mml-m7-families5-r1", lane="lane1"), task(fix, "queued", lane="lane1")],
                     on_master="Merge lane1 at abc: lane1 families5")
    code, _out, table = check(repo, base, capsys, rule="23")
    assert code == 1 and verdicts(table) == ["**LIVE**"] and f"fix round `{fix}` is queued" in table[0], table


def test_harden3_row3_changes_and_not_merged_is_live_merged_is_historical(tmp_path, capsys, servbot):
    """Row 3 (clarification 2): a CHANGES review with the work not yet in master is live; once the bare name is in a master
    subject every CHANGES review counts as handled (Servbot held the tip until the orchestrator released it)."""
    rev = task("mml-m7-families5-r1-review", of="mml-m7-families5-r1", note="x\nVERDICT: CHANGES REQUESTED\nREVIEW: DONE")
    repo, base = r23(tmp_path, servbot, [task("mml-m7-families5-r1", lane="lane1"), rev])
    code, _out, table = check(repo, base, capsys, rule="23")
    assert code == 1 and verdicts(table) == ["**LIVE**"] and "a CHANGES review and the work not in master" in table[0], table
    servbot.clear()
    repo, base = r23(subdir(tmp_path), servbot, [task("mml-m7-families5-r1", lane="lane1"), rev],
                     on_master="Merge lane1 at abc: lane1 families5 r1")
    code, _out, table = check(repo, base, capsys, rule="23")
    assert code == 0 and verdicts(table) == ["**historical**"] and "(the work is in master)" in table[0], table
    # m7-harden8fix r1 (harden8 review P2 #5; ruling 23 21:35): a bare task merge title committed after the review finished
    # lands the reviewed task (m7-harden6 r1 refused every unnumbered subject); one older than the review still does not
    servbot.clear()
    e = tmp_path / "e"
    e.mkdir()
    repo, base = r23(e, servbot, [task("mml-m7-families5-r1", lane="lane1"), rev],
                     on_master="Merge lane1 at abc: lane1 families5")
    code, _out, table = check(repo, base, capsys, rule="23")
    assert code == 0 and verdicts(table) == ["**historical**"] and "(after its review)" in table[0], table
    servbot[:] = [task("mml-m7-families5-r1", lane="lane1"),
                  task("mml-m7-families5-r1-review", created=time.time() + 86400, of="mml-m7-families5-r1", note=CHG)]
    code, _out, table = check(repo, base, capsys, rule="23")
    assert code == 1 and verdicts(table) == ["**LIVE**"], table
    # an announcement is no landing; a fix round's own CHANGES review counts too
    servbot.clear()
    frev = task("mml-m7-families5fix-r1-review", of="mml-m7-families5fix-r1", note="VERDICT: CHANGES REQUESTED")
    d = tmp_path / "c"
    d.mkdir()
    repo, base = r23(d, servbot, [task("mml-m7-families5-r1", lane="lane1"), task("mml-m7-families5fix-r1", lane="lane1"), frev],
                     on_master="[docs] claims: m7-families5 r1 row")
    code, _out, table = check(repo, base, capsys, rule="23")
    assert code == 1 and verdicts(table) == ["**LIVE**"], table


def test_harden3_row3_the_exact_attempt_decides(tmp_path, capsys, servbot):
    """Row 3: the row's task by exact id and attempt (none = r1): an r1 row is judged by r1's record, not by another attempt."""
    repo, base = r23(tmp_path, servbot, [task("mml-m7-families5-r1", lane="lane1"), task("mml-m7-families5-r2", "running", lane="lane1")])
    code, _out, table = check(repo, base, capsys, rule="23")
    assert code == 0 and verdicts(table) == ["**historical**"], table
    servbot.clear()
    row2 = ("lane1", "m7-families5 r2: st05/talk_npcs.c 80111898 actor", "in progress")
    repo, base = r23(subdir(tmp_path), servbot, [task("mml-m7-families5-r1", lane="lane1"),
                                                 task("mml-m7-families5-r2", "running", lane="lane1")], row=row2)
    code, _out, table = check(repo, base, capsys, rule="23")
    assert code == 1 and verdicts(table) == ["**LIVE**"], table


def test_harden3_row3_only_an_unreadable_servbot_is_unknown(tmp_path, capsys, servbot, monkeypatch):
    """Row 3: a failing Servbot call is the only unknown, and every row is LIVE (ruling 23 fails closed; no exit 2)."""
    repo, base = r23(tmp_path, servbot, [])

    def boom():
        raise namepreflight.Error("servbot ls: exit 1: database locked")
    monkeypatch.setattr(namepreflight, "servbot_tasks", boom)
    code, _out, table = check(repo, base, capsys, rule="23")
    assert code == 1 and verdicts(table) == ["**LIVE**"] and "Servbot cannot be read" in table[0], table


def test_harden3_row3_own_lane_rows_and_the_default_rule(tmp_path, capsys, servbot):
    """Row 3: this lane's own row never blocks (ruling 23 counts other lanes' claims); ruling 23 is the default; --late is a
    base-rule clause (usage error under ruling 23)."""
    repo, base = r23(tmp_path, servbot, [task("mml-m7-namesw1-r1", "running", lane="swfix")],
                     row=("swfix", "m7-namesw1 r1: st05/talk_npcs.c", "in progress"))
    code = namepreflight.main([f"{base}..HEAD", "--repo", str(repo), "--lane", "swfix", "--evidence"])
    out = capsys.readouterr().out
    table = [ln for ln in out.splitlines() if ln.startswith("| `")]
    assert code == 0 and verdicts(table) == ["**own-lane**"] and "live test: ruling 23" in out, out
    code, out, _t = check(repo, base, capsys, "--late", "HEAD", "--base", "HEAD", rule="23")
    assert code == 2 and "--late needs --rule base" in out, out


# --- m7-harden4 row 1: harden3 review P2 #1-#3 (ruling 23's live test, advisory under ruling 22) -----------------------------
CHG = "x\nVERDICT: CHANGES REQUESTED\nREVIEW: DONE"
APP = "x\nVERDICT: APPROVE\nREVIEW: DONE"


@pytest.mark.parametrize("state", [None, "weird"])
def test_harden4_row1_only_queued_or_running_is_live(tmp_path, capsys, servbot, state):
    """P2 #1: a missing or an unknown state is not queued or running: with a readable queue and no unmerged CHANGES review the
    row is historical, for the task and for a fix round alike (the 21:35 clarification). Parked and ready were here until
    m7-retrotool8 (they are running's waits: test_retrotool8_parked_and_ready_tasks_hold_their_claims)."""
    repo, base = r23(tmp_path, servbot, [task("mml-m7-families5-r1", state, lane="lane1")])
    code, _out, table = check(repo, base, capsys, rule="23")
    assert code == 0 and verdicts(table) == ["**historical**"], table
    servbot.clear()
    repo, base = r23(subdir(tmp_path), servbot, [task("mml-m7-families5-r1", lane="lane1"),
                                                 task("mml-m7-families5fix-r1", state, lane="lane1")])
    code, _out, table = check(repo, base, capsys, rule="23")
    assert code == 0 and verdicts(table) == ["**historical**"], table


# m7-retrotool8 r1 (retro 2026-11-27 #3; m7-stgfam5plus6 r1 review P3 #4): a parked task is a running task parked on a job, and a
# ready one is that task with its job done, waiting to resume on its lane: both keep their claims live ([N2]), as Servbot does.
@pytest.mark.parametrize("state", ["parked", "ready"])
def test_retrotool8_parked_and_ready_tasks_hold_their_claims(tmp_path, capsys, servbot, state):
    """Failing control (the review's pcbounds3 case): the row's task, or a fix round of it, parked or ready, no CHANGES review ->
    LIVE, exit 1 (it was `historical`, exit 0, before this change). Valid counterpart: the same task done -> historical."""
    repo, base = r23(tmp_path, servbot, [task("mml-m7-families5-r1", state, lane="lane1")])
    code, _out, table = check(repo, base, capsys, rule="23")
    assert code == 1 and verdicts(table) == ["**LIVE**"] and f"`mml-m7-families5-r1` is {state}" in table[0], table
    servbot.clear()
    repo, base = r23(subdir(tmp_path), servbot, [task("mml-m7-families5-r1", lane="lane1"),
                                                 task("mml-m7-families5fix-r1", state, lane="lane1")])
    code, _out, table = check(repo, base, capsys, rule="23")
    assert code == 1 and verdicts(table) == ["**LIVE**"] and f"fix round `mml-m7-families5fix-r1` is {state}" in table[0], table
    servbot.clear()
    (tmp_path / "c").mkdir()
    repo, base = r23(tmp_path / "c", servbot, [task("mml-m7-families5-r1", lane="lane1")])
    code, _out, table = check(repo, base, capsys, rule="23")
    assert code == 0 and verdicts(table) == ["**historical**"], table


def test_retrotool8_live_states_hold_what_servbot_holds():
    """namepreflight's live states are Servbot's queued state plus every state whose claims Servbot holds (core.HOLDING), so a
    claim the queue still enforces is never judged historical here."""
    import os
    import re
    src = Path(os.environ.get("SERVBOT_SRC") or Path.home() / "servbot")
    if not (src / "servbot" / "core.py").is_file():
        pytest.skip(f"no Servbot source at {src} (set SERVBOT_SRC)")
    text = (src / "servbot" / "core.py").read_text()
    m = re.search(r"^HOLDING = \(([^)]*)\)", text, re.M)
    assert m, "servbot core.HOLDING not found"
    holding = set(re.findall(r'"(\w+)"', m.group(1)))
    assert holding and holding | {"queued"} == set(namepreflight.LIVE_STATES), (holding, namepreflight.LIVE_STATES)


@pytest.mark.parametrize("parent", ["mml-m7-families5-r1", "mml-m7-families5fix-r1"])
def test_harden4_row1_a_pending_review_keeps_the_last_verdict(tmp_path, capsys, servbot, parent):
    """P2 #2: a newer review without a verdict (queued, running, or done with no VERDICT line) leaves the earlier finished
    CHANGES verdict in effect, for the task and for a fix round; a newer finished APPROVE replaces it."""
    recs = [task("mml-m7-families5-r1", lane="lane1"), task("mml-m7-families5fix-r1", lane="lane1"),
            task(parent + "-review", of=parent, note=CHG),
            task(parent + "-review2", "queued", created=NEW + 7200, of=parent),
            task(parent + "-review3", "running", created=NEW + 7300, of=parent, note="half way"),
            task(parent + "-review4", "done", created=NEW + 7400, of=parent, note="no verdict line")]
    repo, base = r23(tmp_path, servbot, recs)
    code, _out, table = check(repo, base, capsys, rule="23")
    assert code == 1 and verdicts(table) == ["**LIVE**"] and f"`{parent}-review`" in table[0], table
    servbot.clear()
    repo, base = r23(subdir(tmp_path), servbot, recs + [task(parent + "-review5", created=NEW + 7500, of=parent, note=APP)])
    code, _out, table = check(repo, base, capsys, rule="23")
    assert code == 0 and verdicts(table) == ["**historical**"], table


def test_harden4_row1_a_merged_tip_is_a_landing(tmp_path, capsys, servbot, monkeypatch):
    """P2 #3: a CHANGES review whose task's tip reached master under a generic subject (no commit or merge title names the
    task) is merged: `servbot tip ls --all` says merged and the tip's revision is an ancestor of master."""
    recs = [task("mml-m7-families5-r1", lane="lane1"), task("mml-m7-families5-r1-review", of="mml-m7-families5-r1", note=CHG)]
    repo, base = make_repo(tmp_path, ROW)
    run(repo, "checkout", "-q", "-b", "lane1", "master")
    write(repo, "docs/lane1.txt", "work\n")
    run(repo, "add", "-A")
    run(repo, "commit", "-q", "-m", "[docs] some lane work")
    rev = run(repo, "rev-parse", "HEAD")
    run(repo, "checkout", "-q", "master")
    run(repo, "merge", "-q", "--no-ff", "-m", "Merge a lane tip", "lane1")
    run(repo, "checkout", "-q", "swfix")
    base = step0(repo)
    rename(repo)
    servbot += recs
    tips = []
    monkeypatch.setattr(namepreflight, "servbot_tips", lambda: list(tips))
    code, _out, table = check(repo, base, capsys, rule="23")
    assert code == 1 and verdicts(table) == ["**LIVE**"], table          # no tip recorded: no landing
    tips[:] = [{"id": "t1", "lane": "lane1", "rev": rev, "state": "open", "tasks": ["mml-m7-families5-r1"], "fixes": []}]
    code, _out, table = check(repo, base, capsys, rule="23")
    assert code == 1 and verdicts(table) == ["**LIVE**"], table          # an open tip is not merged
    tips[:] = [{"id": "t1", "lane": "lane1", "rev": "0" * 40, "state": "merged", "tasks": ["mml-m7-families5-r1"], "fixes": []}]
    code, _out, table = check(repo, base, capsys, rule="23")
    assert code == 1 and verdicts(table) == ["**LIVE**"], table          # merged, but its revision is not on master
    tips[:] = [{"id": "t1", "lane": "lane1", "rev": rev, "state": "merged", "tasks": [], "fixes": ["mml-m7-families5-r1"]}]
    code, _out, table = check(repo, base, capsys, rule="23")
    assert code == 0 and verdicts(table) == ["**historical**"] and "tip `t1`" in table[0], table


def test_harden4_row1_unreadable_tips_keep_an_unmerged_changes_live(tmp_path, capsys, servbot, monkeypatch):
    """P2 #3: when `servbot tip ls` fails, a CHANGES review without a master subject stays LIVE, and the citation says why."""
    recs = [task("mml-m7-families5-r1", lane="lane1"), task("mml-m7-families5-r1-review", of="mml-m7-families5-r1", note=CHG)]
    repo, base = r23(tmp_path, servbot, recs)

    def boom():
        raise namepreflight.Error("servbot tip ls: exit 1")
    monkeypatch.setattr(namepreflight, "servbot_tips", boom)
    code, _out, table = check(repo, base, capsys, rule="23")
    assert code == 1 and verdicts(table) == ["**LIVE**"] and "tips cannot be read" in table[0], table


def test_harden4_row1_tips_wrapper_runs_tip_ls_all_json(monkeypatch):
    seen = {}

    class P:
        returncode, stdout, stderr = 0, '[{"id": "t1", "state": "merged"}]', ""

    def fake_run(cmd, **kw):
        seen["cmd"] = cmd
        return P()

    monkeypatch.setattr(namepreflight.subprocess, "run", fake_run)
    assert namepreflight.servbot_tips() == [{"id": "t1", "state": "merged"}]
    assert seen["cmd"][1:] == ["-m", "servbot", "tip", "ls", "--all", "--json"]


# --- m7-harden4fix r1 (harden4 review P2 #1): landing evidence is judged per CHANGES review -----------------------------------
def lane_tip(tmp_path, name="lane1"):
    """A fixture repo whose master merged one lane commit under a generic title before BASE; (repo, base, the lane commit)."""
    repo, base = make_repo(tmp_path, ROW)
    run(repo, "checkout", "-q", "-b", name, "master")
    write(repo, f"docs/{name}.txt", "work\n")
    run(repo, "add", "-A")
    run(repo, "commit", "-q", "-m", "[docs] some lane work")
    rev = run(repo, "rev-parse", "HEAD")
    run(repo, "checkout", "-q", "master")
    run(repo, "merge", "-q", "--no-ff", "-m", "Merge a lane tip", name)
    run(repo, "checkout", "-q", "swfix")
    base = step0(repo)
    rename(repo)
    return repo, base, rev


def test_harden4fix_an_older_merged_tip_leaves_a_later_fix_round_live(tmp_path, capsys, servbot, monkeypatch):
    """P2 #1: a merged tip that holds only the original task (closed before fix2 existed) does not land fix2's later CHANGES
    review; a later merged tip that carries fix2 in its `fixes` does."""
    repo, base, rev = lane_tip(tmp_path)
    fix2 = "mml-m7-families5fix2-r1"
    servbot += [task("mml-m7-families5-r1", lane="lane1"), task(fix2, created=NEW + 86400, lane="lane1"),
                task(fix2 + "-review", created=NEW + 90000, of=fix2, note=CHG)]
    tips = [{"id": "t1", "lane": "lane1", "rev": rev, "state": "merged", "tasks": ["mml-m7-families5-r1"], "fixes": []}]
    monkeypatch.setattr(namepreflight, "servbot_tips", lambda: list(tips))
    code, _out, table = check(repo, base, capsys, rule="23")
    assert code == 1 and verdicts(table) == ["**LIVE**"] and f"`{fix2}-review`" in table[0], table
    tips.append({"id": "t2", "lane": "lane1", "rev": rev, "state": "merged", "tasks": [], "fixes": [fix2]})
    code, _out, table = check(repo, base, capsys, rule="23")
    assert code == 0 and verdicts(table) == ["**historical**"] and "tip `t2`" in table[0], table


def test_harden4fix_the_reviewed_revision_on_master_is_a_landing(tmp_path, capsys, servbot):
    """P2 #1: the fix round's last commit (the `..SHA` its review names) is an ancestor of master: its work landed, whatever
    the tip records say; a reviewed revision master does not hold leaves the review open."""
    repo, base, rev = lane_tip(tmp_path)
    fix2 = "mml-m7-families5fix2-r1"
    recs = [task("mml-m7-families5-r1", lane="lane1"), task(fix2, lane="lane1")]
    servbot += recs + [task(fix2 + "-review", of=fix2, note=f"Reviewed `{'1' * 40}..{'2' * 40}`.\n{CHG}")]
    code, _out, table = check(repo, base, capsys, rule="23")
    assert code == 1 and verdicts(table) == ["**LIVE**"], table
    servbot[:] = recs + [task(fix2 + "-review", of=fix2, note=f"Reviewed `{'1' * 40}..{rev}`.\n{CHG}")]
    code, _out, table = check(repo, base, capsys, rule="23")
    assert code == 0 and verdicts(table) == ["**historical**"] and "reviewed revision" in table[0], table


def test_harden4fix_a_family_subject_counts_only_after_the_review(tmp_path, capsys, servbot):
    """P2 #1: a master subject naming the row's task but committed before the fix round's review finished does not land that
    review. m7-harden6 r1 (harden5 review P2 #1): neither does one committed after it, nor an unnumbered subject naming the
    fix round itself (none can tell which round it carries); one naming the fix round's own attempt does."""
    fix2 = "mml-m7-families5fix2-r1"
    later = time.time() + 30 * 86400
    recs = [task("mml-m7-families5-r1", lane="lane1"), task(fix2, created=later, lane="lane1"),
            task(fix2 + "-review", created=later, of=fix2, note=CHG)]
    repo, base = r23(tmp_path, servbot, recs, on_master="Merge lane1: m7-families5")
    code, _out, table = check(repo, base, capsys, rule="23")
    assert code == 1 and verdicts(table) == ["**LIVE**"], table          # the family subject predates fix2's review
    servbot.clear()
    recs[2] = task(fix2 + "-review", of=fix2, note=CHG)                   # the review finished before the subject
    repo, base = r23(subdir(tmp_path), servbot, recs, on_master="Merge lane1: m7-families5")
    code, _out, table = check(repo, base, capsys, rule="23")
    assert code == 1 and verdicts(table) == ["**LIVE**"], table          # after the review, but unnumbered (harden6)
    servbot.clear()
    recs[2] = task(fix2 + "-review", created=later, of=fix2, note=CHG)
    d = tmp_path / "c"
    d.mkdir()
    repo, base = r23(d, servbot, recs, on_master="Merge lane1: m7-families5fix2")
    code, _out, table = check(repo, base, capsys, rule="23")
    assert code == 1 and verdicts(table) == ["**LIVE**"], table          # the fix round's name, unnumbered (harden6)
    servbot.clear()
    d = tmp_path / "d"
    d.mkdir()
    repo, base = r23(d, servbot, recs, on_master="Merge lane1: m7-families5fix2 r1")
    code, _out, table = check(repo, base, capsys, rule="23")
    assert code == 0 and verdicts(table) == ["**historical**"], table


# m7-harden5 r1 row 2 (harden4fix review P2 #1 and #2): a landing is evidence for the reviewed attempt itself

ROW_R2 = ("lane1", "m7-families5 r2: st05/talk_npcs.c 80111898 actor", "in review")


@pytest.mark.parametrize("subject", ["Merge m7-families5-r1", "Merge lane1: m7-families5 r1"])
def test_harden5_a_subject_naming_another_attempt_does_not_land_a_later_attempt(tmp_path, capsys, servbot, subject):
    """P2 #1, probe 1: an earlier `Merge m7-families5-r1` on master is evidence for r1 only: r2's CHANGES review stays open."""
    recs = [task("mml-m7-families5-r1", lane="lane1"), task("mml-m7-families5-r2", lane="lane1"),
            task("mml-m7-families5-r2-review", of="mml-m7-families5-r2", note=CHG)]
    repo, base = r23(tmp_path, servbot, recs, row=ROW_R2, on_master=subject)
    code, _out, table = check(repo, base, capsys, rule="23")
    assert code == 1 and verdicts(table) == ["**LIVE**"], table
    # the same attempt named, or none, is still a landing when the reviewed revision is unknown
    servbot.clear()
    repo, base = r23(subdir(tmp_path), servbot, recs, row=ROW_R2, on_master="Merge m7-families5-r2")
    code, _out, table = check(repo, base, capsys, rule="23")
    assert code == 0 and verdicts(table) == ["**historical**"], table


def test_harden5_a_parent_attempt_merged_after_a_fix_review_does_not_land_the_fix(tmp_path, capsys, servbot):
    """P2 #1, probe 2: a delayed merge naming `m7-families5 r1` after the fix round's CHANGES review is the original task's
    landing, not the fix round's: the review stays open (a plain family subject after the review and a merged tip carrying
    the fix round still land it: test_harden4fix_*)."""
    fix = "mml-m7-families5fix-r1"
    recs = [task("mml-m7-families5-r1", lane="lane1"), task(fix, lane="lane1"), task(fix + "-review", of=fix, note=CHG)]
    repo, base = r23(tmp_path, servbot, recs, on_master="Merge lane1: m7-families5 r1")
    code, _out, table = check(repo, base, capsys, rule="23")
    assert code == 1 and verdicts(table) == ["**LIVE**"] and f"`{fix}-review`" in table[0], table


def test_harden5_a_known_reviewed_revision_off_master_is_not_landed_by_any_subject(tmp_path, capsys, servbot):
    """P2 #1: when the review names its reviewed revision, ancestry decides: a master subject naming the task (no attempt)
    cannot land a reviewed tip master does not hold."""
    recs = [task("mml-m7-families5-r1", lane="lane1"),
            task("mml-m7-families5-r1-review", of="mml-m7-families5-r1",
                 note=f"Reviewed `{'1' * 40}..{'2' * 40}` in the lane.\n{CHG}")]
    repo, base = r23(tmp_path, servbot, recs, on_master="Merge lane1 at abc: lane1 families5")
    code, _out, table = check(repo, base, capsys, rule="23")
    assert code == 1 and verdicts(table) == ["**LIVE**"], table


def test_harden5_a_comparison_range_is_not_the_reviewed_revision(tmp_path, capsys, servbot):
    """P2 #2: a note headed `Reviewed A..B` with B off master that also cites a comparison `A..C` with C on master: C is no
    reviewed revision; the review stays open and C is never cited. Two different reviewed ranges are ambiguous: unresolved."""
    repo, base, rev = lane_tip(tmp_path)
    fix2 = "mml-m7-families5fix2-r1"
    recs = [task("mml-m7-families5-r1", lane="lane1"), task(fix2, lane="lane1")]
    note = f"Reviewed `{'1' * 40}..{'2' * 40}`.\nThe known-good comparison `{'1' * 40}..{rev}` passed.\n{CHG}"
    servbot += recs + [task(fix2 + "-review", of=fix2, note=note)]
    code, _out, table = check(repo, base, capsys, rule="23")
    assert code == 1 and verdicts(table) == ["**LIVE**"] and rev[:10] not in table[0], table
    servbot[:] = recs + [task(fix2 + "-review", of=fix2, note=f"Reviewed `{'1' * 40}..{rev}`.\nReviewed `{'1' * 40}..{'2' * 40}`.\n{CHG}")]
    code, _out, table = check(repo, base, capsys, rule="23")
    assert code == 1 and verdicts(table) == ["**LIVE**"], table
    # the reviewed range in the review's report file when the note has none
    report = tmp_path / "review.md"
    report.write_text(f"Reviewed `{'1' * 40}..{rev}` in the lane.\nVERDICT: CHANGES REQUESTED\n")
    servbot[:] = recs + [dict(task(fix2 + "-review", of=fix2, note=CHG), report=str(report))]
    code, _out, table = check(repo, base, capsys, rule="23")
    assert code == 0 and verdicts(table) == ["**historical**"] and "reviewed revision" in table[0], table


# --- m7-harden6 r1 (harden5 review, 2 P2): unnumbered subjects and reviewed-range headers ------------------------------------
ROW_DEMO = ("lane1", "m7-families5 r2: st05/talk_npcs.c 80111898 actor", "in review")


def test_harden6_an_unnumbered_subject_does_not_land_a_later_attempt(tmp_path, capsys, servbot, monkeypatch):
    """P2 #1, probe 1: `Merge lane1: m7-families5` (no attempt, and before r2's CHANGES review) does not close r2; a merged
    tip carrying the exact id `mml-m7-families5-r2` does."""
    r2 = "mml-m7-families5-r2"
    recs = [task("mml-m7-families5-r1", lane="lane1"), task(r2, lane="lane1"),
            task(r2 + "-review", created=time.time() + 86400, of=r2, note=CHG)]
    repo, base = r23(tmp_path, servbot, recs, row=ROW_DEMO, on_master="Merge lane1: m7-families5")
    code, _out, table = check(repo, base, capsys, rule="23")
    assert code == 1 and verdicts(table) == ["**LIVE**"], table
    rev = run(repo, "rev-parse", "master^2")
    tips = [{"id": "t9", "lane": "lane1", "rev": rev, "state": "merged", "tasks": [], "fixes": ["mml-m7-families5-r1"]}]
    monkeypatch.setattr(namepreflight, "servbot_tips", lambda: list(tips))
    code, _out, table = check(repo, base, capsys, rule="23")
    assert code == 1 and verdicts(table) == ["**LIVE**"], table          # a tip of r1 is no landing of r2
    tips[0]["fixes"].append(r2)
    code, _out, table = check(repo, base, capsys, rule="23")
    assert code == 0 and verdicts(table) == ["**historical**"] and "tip `t9`" in table[0], table


def test_harden6_an_unnumbered_parent_subject_after_a_fix_review_does_not_land_the_fix(tmp_path, capsys, servbot,
                                                                                      monkeypatch):
    """P2 #1, probe 2: the same unnumbered title dated after the fix round's CHANGES review does not close the fix (the
    parent's landing only); the positive case, a merged tip carrying the fix, stays."""
    fix = "mml-m7-families5fix-r1"
    recs = [task("mml-m7-families5-r1", lane="lane1"), task(fix, lane="lane1"), task(fix + "-review", of=fix, note=CHG)]
    repo, base = r23(tmp_path, servbot, recs, on_master="Merge lane1: m7-families5")
    code, _out, table = check(repo, base, capsys, rule="23")
    assert code == 1 and verdicts(table) == ["**LIVE**"] and f"`{fix}-review`" in table[0], table
    rev = run(repo, "rev-parse", "master^2")
    monkeypatch.setattr(namepreflight, "servbot_tips", lambda: [
        {"id": "t9", "lane": "lane1", "rev": rev, "state": "merged", "tasks": [], "fixes": [fix]}])
    code, _out, table = check(repo, base, capsys, rule="23")
    assert code == 0 and verdicts(table) == ["**historical**"] and "tip `t9`" in table[0], table


def test_harden6_a_comparison_on_a_reviewed_line_supplies_no_revision(tmp_path, capsys, servbot):
    """P2 #2, probe 1: `Reviewed the known-good comparison A..C` with C on master is no reviewed revision: C is never cited
    and the review stays open."""
    repo, base, rev = lane_tip(tmp_path)
    fix2 = "mml-m7-families5fix2-r1"
    recs = [task("mml-m7-families5-r1", lane="lane1"), task(fix2, lane="lane1")]
    servbot += recs + [task(fix2 + "-review", of=fix2, note=f"Reviewed the known-good comparison {'1' * 40}..{rev}.\n{CHG}")]
    code, _out, table = check(repo, base, capsys, rule="23")
    assert code == 1 and verdicts(table) == ["**LIVE**"] and rev[:10] not in table[0], table


@pytest.mark.parametrize("header", ["Range: {a}..{b}", "Range {a}..{b}", "Range: **{a}..{b}**", "Range: `{a}..{b}` in lane1"])
def test_harden6_a_range_header_with_an_unmerged_tip_keeps_the_review_open(tmp_path, capsys, servbot, header):
    """P2 #2, probe 2: a `Range: A..B` header (the form of .team/m7-bigcodegen3b-r1-review.md) names the reviewed revision:
    B off master keeps the review open even beside a same-attempt subject; B on master lands it."""
    recs = [task("mml-m7-families5-r1", lane="lane1")]
    note = header.format(a="1" * 40, b="2" * 40) + "\n" + CHG
    servbot += recs + [task("mml-m7-families5-r1-review", of="mml-m7-families5-r1", note=note)]
    repo, base = r23(tmp_path, [], [], on_master="Merge lane1: m7-families5 r1")
    code, _out, table = check(repo, base, capsys, rule="23")
    assert code == 1 and verdicts(table) == ["**LIVE**"], table
    master = run(repo, "rev-parse", "master")
    servbot[1] = task("mml-m7-families5-r1-review", of="mml-m7-families5-r1",
                      note=header.format(a="1" * 40, b=master) + "\n" + CHG)
    code, _out, table = check(repo, base, capsys, rule="23")
    assert code == 0 and verdicts(table) == ["**historical**"] and "reviewed revision" in table[0], table


def test_harden6_conflicting_reviewed_headers_do_not_fall_through_to_a_subject(tmp_path, capsys, servbot):
    """P2 #2, probe 3: two different `Reviewed` headers beside a matching same-attempt subject stay unresolved: LIVE. A short
    and a full sha of the same tip are one revision, and a note and a report that disagree are ambiguous too."""
    recs = [task("mml-m7-families5-r1", lane="lane1")]
    repo, base = r23(tmp_path, [], [], on_master="Merge lane1: m7-families5 r1")
    master = run(repo, "rev-parse", "master")
    note = f"Reviewed `{'1' * 40}..{master}`.\nReviewed `{'1' * 40}..{'2' * 40}`.\n{CHG}"
    servbot += recs + [task("mml-m7-families5-r1-review", of="mml-m7-families5-r1", note=note)]
    code, _out, table = check(repo, base, capsys, rule="23")
    assert code == 1 and verdicts(table) == ["**LIVE**"], table
    note = f"Reviewed `{'1' * 40}..{master}`.\nRange: {'1' * 12}..{master[:12]}\n{CHG}"
    servbot[1] = task("mml-m7-families5-r1-review", of="mml-m7-families5-r1", note=note)
    code, _out, table = check(repo, base, capsys, rule="23")
    assert code == 0 and verdicts(table) == ["**historical**"] and "reviewed revision" in table[0], table
    report = tmp_path / "review.md"
    report.write_text(f"Reviewed `{'1' * 40}..{'2' * 40}` in lane1.\n")
    servbot[1] = dict(task("mml-m7-families5-r1-review", of="mml-m7-families5-r1", note=f"Reviewed `{'1' * 40}..{master}`.\n{CHG}"),
                      report=str(report))
    code, _out, table = check(repo, base, capsys, rule="23")
    assert code == 1 and verdicts(table) == ["**LIVE**"], table


@pytest.mark.parametrize("line, ok", [
    ("Reviewed `{a}..{b}` in `/home/x/MML1-lane6`.", True),
    ("Reviewed exactly `{a}..{b}` in lane3.", True),
    ("Reviewed `/home/x/MML1-lane4` at immutable range `{a}..{b}`.", True),
    ("Reviewed lane6's `{a}..{b}` against the coder brief.", True),
    ("Reviewed swfix `{a}..{b}`.", True),
    ("Reviewed the known-good comparison `{a}..{b}`.", False),
    ("Reviewed against base `{a}..{b}`.", False),
])
def test_harden6_reviewed_header_forms(line, ok):
    """The header forms seen in .team/*review*.md give the revision; a line describing another range gives none."""
    sha, _why = namepreflight.reviewed_tip({"note": line.format(a="a" * 40, b="b" * 40)})
    assert (sha == "b" * 40) is ok, (line, sha, _why)


@pytest.mark.parametrize("line, ok", [
    ("Reviewed `known-good comparison` `{a}..{b}`", False),
    ("Reviewed `{a}..{b}` only as the known-good comparison.", False),
    ("Reviewed `{a}..{b}` for comparison.", False),
    ("Range: **{a}..{b}** (the baseline range)", False),
    ("Reviewed `{a}..{b}` in `/home/x/MML1-swfix`. BASE is the Step 0 merge, compared with master.", True),
    ("Reviewed `{a}..{b}` in `/home/x/MML1-decomp` against the fix brief and the prior P2.", True),
    ("Reviewed `/home/x/MML1-decomp` at `{b}`, exactly `{a}..{b}`.", True),
    ("Range: `{a}..{b}` in `~/MML1-lane3` (HEAD = tip).", True),
    ("Reviewed `{a}..{b}` on the clean, stationary `lane3` checkout. Findings follow.", True),
    # m7-harden7fix r1 (harden7 review P2 #1): a later clause that only casts the range; controls that say more
    ("Reviewed `{a}..{b}` on master; comparison only.", False),
    ("Reviewed `{a}..{b}` on master; for comparison.", False),
    ("Reviewed `{a}..{b}` on master. Used only for comparison.", False),
    ("Reviewed `{a}..{b}` in `/home/x/MML1-review-t9q`; baseline T9p findings are excluded.", True),
    ("Reviewed `{a}..{b}` in `MML1-swfix`. Compared the task's first-parent commits and the delta.", True),
    # m7-harden8 r1 (harden7fix review P2 #1): a casting clause with its comparison target; controls that say more
    ("Reviewed `{a}..{b}` on master. Used only for comparison with master.", False),
    ("Reviewed `{a}..{b}` on master; comparison only, against lane3's tip.", False),
    ("Reviewed `{a}..{b}` on master. Kept for comparison to the previous round.", False),
    ("Reviewed `{a}..{b}` on master. Used only for comparison with `{a}`.", False),
    ("Reviewed `{a}..{b}` in `MML1-swfix`. Compared with master, the range adds two fixtures.", True),
    ("Reviewed `{a}..{b}` in `MML1-swfix`. Used for comparison with master and reviewed in full against the brief.", True),
])
def test_harden7_comparison_label_or_qualifier_gives_no_revision(line, ok):
    """harden6 review P2 #1: a backticked comparison label before the range, or a comparison qualifier in the first sentence
    after it, makes the line no reviewed-range header; the forms of .team/*review*.md (a place, `against the fix brief`, a
    later sentence) still give the revision."""
    sha, why = namepreflight.reviewed_tip({"note": line.format(a="a" * 40, b="b" * 40)})
    assert (sha == "b" * 40) is ok, (line, sha, why)


@pytest.mark.parametrize("header", [
    "Reviewed `known-good comparison` `{a}..{b}`",
    "Reviewed `{a}..{b}` only as the known-good comparison.",
    "Reviewed `{a}..{b}` on master; comparison only.",
    "Reviewed `{a}..{b}` on master. Used only for comparison.",
    "Reviewed `{a}..{b}` on master. Used only for comparison with master.",     # m7-harden8 r1 (harden7fix review P2 #1)
])
def test_harden7_comparison_tip_on_master_does_not_close_a_changes_review(tmp_path, capsys, servbot, header):
    """harden6 review P2 #1 probes: the only master revision is the comparison's tip; the CHANGES review is not closed by it:
    LIVE, never historical."""
    recs = [task("mml-m7-families5-r2", lane="lane1")]
    repo, base = r23(tmp_path, [], [], row=ROW_R2)
    master = run(repo, "rev-parse", "master")
    servbot += recs + [task("mml-m7-families5-r2-review", of="mml-m7-families5-r2",
                            note=header.format(a="1" * 40, b=master) + "\n" + CHG)]
    code, _out, table = check(repo, base, capsys, rule="23")
    assert code == 1 and verdicts(table) == ["**LIVE**"], table


def test_harden7_conflicting_reviewed_ranges_are_shown(tmp_path, capsys, servbot):
    """harden6 review P3 #3: the LIVE row names the conflict (two reviewed ranges), not only the generic refusal; a reviewed
    revision off master is named too."""
    recs = [task("mml-m7-families5-r1", lane="lane1")]
    repo, base = r23(tmp_path, [], [], on_master="Merge lane1: m7-families5 r1")
    master = run(repo, "rev-parse", "master")
    note = f"Reviewed `{'1' * 40}..{master}`.\nReviewed `{'1' * 40}..{'2' * 40}`.\n{CHG}"
    servbot += recs + [task("mml-m7-families5-r1-review", of="mml-m7-families5-r1", note=note)]
    code, _out, table = check(repo, base, capsys, rule="23")
    assert code == 1 and verdicts(table) == ["**LIVE**"], table
    assert "ambiguous: 2 reviewed ranges in its note" in table[0], table
    servbot[1] = task("mml-m7-families5-r1-review", of="mml-m7-families5-r1",
                      note=f"Reviewed `{'1' * 40}..{'2' * 40}`.\n{CHG}")
    code, _out, table = check(repo, base, capsys, rule="23")
    assert code == 1 and "its reviewed revision 2222222222 (from its note) is not on master" in table[0], table


# --- m7-harden8fix r1 (harden8 review P2 #4 and #5) ---------------------------------------------------------------------------


@pytest.mark.parametrize("target", ["origin/master", "refs/heads/master", "refs/remotes/origin/master", "origin/master's tip"])
def test_harden8fix_a_qualified_ref_comparison_target_does_not_close_a_changes_review(tmp_path, capsys, servbot, target):
    """P2 #4: `Used only for comparison with origin/master` (a qualified Git ref) casts the range as a comparison like bare
    `master`: the comparison tip on master does not close the CHANGES review (LIVE)."""
    recs = [task("mml-m7-families5-r2", lane="lane1")]
    repo, base = r23(tmp_path, [], [], row=ROW_R2)
    master = run(repo, "rev-parse", "master")
    servbot += recs + [task("mml-m7-families5-r2-review", of="mml-m7-families5-r2",
                            note=f"Reviewed `{'1' * 40}..{master}` on master. Used only for comparison with {target}.\n{CHG}")]
    code, _out, table = check(repo, base, capsys, rule="23")
    assert code == 1 and verdicts(table) == ["**LIVE**"], table


@pytest.mark.parametrize("target, ok", [("origin/master", False), ("refs/heads/lane3", False), ("origin/feature/x", True),
                                         ("refs/tags/v1", True)])
def test_harden8fix_git_ref_targets(target, ok):
    """P2 #4 unit check: a qualified ref of a lane or master is a comparison target; another ref is not (the header keeps
    its revision)."""
    line = f"Reviewed `{'a' * 40}..{'b' * 40}` in the lane. Used only for comparison with {target}."
    sha, _why = namepreflight.reviewed_tip({"note": line})
    assert (sha == "b" * 40) is ok, (target, sha)


@pytest.mark.parametrize("title, live", [
    ("Merge lane3: m7-demoprobe", False),                       # the review's probe: the bare task merge title lands it
    ("Merge lane3 at abc: lane3 m7-demoprobe (probes)", False),
    ("Merge lane3: m7-demoprobe r2", True),                     # another attempt named
    ("Merge lane3: m7-demo", True),                             # a parent's name
    ("[docs] m7-demoprobe: notes", True),                       # no merge title
])
def test_harden8fix_a_bare_task_merge_title_after_the_review_is_a_landing(tmp_path, capsys, servbot, title, live):
    """P2 #5: with no reviewed range and no merged-tip record, a master merge title naming the reviewed task's bare name,
    committed after its CHANGES review finished, is landing evidence under ruling 23 (21:35: merge titles count)."""
    row = ("lane3", "m7-demoprobe r1: st05/talk_npcs.c 80111898 actor", "in review")
    recs = [task("mml-m7-demoprobe-r1", lane="lane3"),
            task("mml-m7-demoprobe-r1-review", of="mml-m7-demoprobe-r1", note=CHG)]
    repo, base = r23(tmp_path, servbot, recs, row=row, on_master=title)
    code, _out, table = check(repo, base, capsys, rule="23")
    want = ["**LIVE**"] if live else ["**historical**"]
    assert code == (1 if live else 0) and verdicts(table) == want, table


def test_a_row_master_archived_is_cited_in_the_archive(tmp_path, capsys, servbot):
    """m7-claimsarch1: the row at the rename's parent is no longer in master's docs/claims.md but, word for word, in the archive:
    --evidence cites its archive line at master (not `not on master`)."""
    raw = "| {} | {} | {} |".format(*ROW)
    repo, base = make_repo(tmp_path, ROW)
    servbot += [task("mml-m7-families5-r1")]
    rename(repo)
    run(repo, "checkout", "-q", "master")
    claims(repo)
    write(repo, "docs/claims-archive.md", "# Claims archive\n\n| lane | scope | state |\n|---|---|---|\n" + raw + "\n")
    run(repo, "add", "-A")
    run(repo, "commit", "-q", "-m", "[docs] claims: sweep")
    run(repo, "checkout", "-q", "swfix")
    code, out, table = check(repo, base, capsys)
    (row,) = table
    assert "docs/claims-archive.md:5 at master" in row and "not on master" not in row, row


# --- m7-evidsnap1: Servbot tasks + tips snapshots (tools/mjs/run.py --servbot-snapshot) in place of live Servbot ---------------
def snap_files(tmp_path, tasks, tips):
    import json
    t, p = tmp_path / "tasks.json", tmp_path / "tips.json"
    t.write_text(json.dumps(tasks))
    p.write_text(json.dumps(tips))
    return str(t), str(p)


def merged_tip_case(tmp_path):
    repo, base, rev = lane_tip(tmp_path)
    recs = [task("mml-m7-families5-r1", lane="lane1"), task("mml-m7-families5-r1-review", of="mml-m7-families5-r1", note=CHG)]
    tips = [{"id": "t1", "lane": "lane1", "rev": rev, "state": "merged", "tasks": ["mml-m7-families5-r1"], "fixes": []}]
    return repo, base, recs, tips


def forbid_live(monkeypatch):
    def forbidden():
        pytest.fail("snapshot mode consulted live Servbot")
    monkeypatch.setattr(namepreflight, "servbot_tasks", forbidden)
    monkeypatch.setattr(namepreflight, "servbot_tips", forbidden)


def test_evidsnap_tips_snapshot_proves_a_merged_tip_as_live_servbot(tmp_path, capsys, servbot, monkeypatch):
    repo, base, recs, tips = merged_tip_case(tmp_path)
    servbot += recs
    monkeypatch.setattr(namepreflight, "servbot_tips", lambda: list(tips))
    code, out, live_table = check(repo, base, capsys, rule="23")
    assert code == 0 and verdicts(live_table) == ["**historical**"] and "tip `t1`" in live_table[0], out
    assert "Servbot: live" in out
    t, p = snap_files(tmp_path, recs, tips)
    forbid_live(monkeypatch)
    code, out, table = check(repo, base, capsys, "--servbot-state", t, "--servbot-tips", p, rule="23")
    assert code == 0 and table == live_table, out                       # the same verdict and citations as live
    assert "Servbot: SNAPSHOT, not live" in out and f"tips `{p}`" in out and "(file time)" in out, out


def test_evidsnap_tasks_only_snapshot_still_cannot_prove_a_merged_tip(tmp_path, capsys, monkeypatch):
    monkeypatch.delenv("SERVBOT_TASK", raising=False)
    repo, base, recs, tips = merged_tip_case(tmp_path)
    t, _p = snap_files(tmp_path, recs, tips)
    forbid_live(monkeypatch)
    code, out, table = check(repo, base, capsys, "--servbot-state", t, rule="23")
    assert code == 1 and verdicts(table) == ["**LIVE**"] and "no merged tips" in table[0], out
    assert "no tips: merged tips unproved" in out


def test_evidsnap_environment_is_the_default(tmp_path, capsys, monkeypatch):
    monkeypatch.delenv("SERVBOT_TASK", raising=False)
    repo, base, recs, tips = merged_tip_case(tmp_path)
    t, p = snap_files(tmp_path, recs, tips)
    forbid_live(monkeypatch)
    monkeypatch.setenv("MML_SERVBOT_TASKS", t)
    monkeypatch.setenv("MML_SERVBOT_TIPS", p)
    monkeypatch.setenv("MML_SERVBOT_CAPTURED", "2026-12-05T10:00:00Z")
    code, out, table = check(repo, base, capsys, rule="23")
    assert code == 0 and verdicts(table) == ["**historical**"], out
    assert "captured 2026-12-05T10:00:00Z" in out, out


@pytest.mark.parametrize("which", ["tasks", "tips"])
@pytest.mark.parametrize("payload", [None, "not json", "{}", "[{}]"], ids=["missing", "not-json", "not-list", "no-id"])
def test_evidsnap_bad_file_is_live(tmp_path, capsys, monkeypatch, which, payload):
    monkeypatch.delenv("SERVBOT_TASK", raising=False)
    repo, base, recs, tips = merged_tip_case(tmp_path)
    t, p = snap_files(tmp_path, recs, tips)
    bad = Path(t if which == "tasks" else p)
    if payload is None:
        bad.unlink()
    else:
        bad.write_text(payload)
    forbid_live(monkeypatch)
    code, out, table = check(repo, base, capsys, "--servbot-state", t, "--servbot-tips", p, rule="23")
    assert code == 1 and verdicts(table) == ["**LIVE**"] and "unknown = LIVE" in table[0], out


def test_evidsnap_content_address_mismatch_is_live(tmp_path, capsys, monkeypatch):
    import hashlib
    import json
    monkeypatch.delenv("SERVBOT_TASK", raising=False)
    repo, base, recs, tips = merged_tip_case(tmp_path)
    t, _p = snap_files(tmp_path, recs, tips)
    good = json.dumps(tips).encode()
    p = tmp_path / (hashlib.sha256(good).hexdigest() + ".json")
    p.write_bytes(good)
    forbid_live(monkeypatch)
    code, out, _table = check(repo, base, capsys, "--servbot-state", t, "--servbot-tips", str(p), rule="23")
    assert code == 0, out                                                # a matching content address reads
    p.write_bytes(good + b" ")
    code, out, table = check(repo, base, capsys, "--servbot-state", t, "--servbot-tips", str(p), rule="23")
    assert code == 1 and verdicts(table) == ["**LIVE**"] and "unknown = LIVE" in table[0], out
    from types import SimpleNamespace
    _tasks, err, _tips, _terr = namepreflight.claim_state(SimpleNamespace(servbot_state=t, servbot_tips=str(p)))
    assert "content does not match its content address" in err


def test_evidsnap_tips_without_tasks_is_a_usage_error(tmp_path, capsys, monkeypatch):
    repo, base, recs, tips = merged_tip_case(tmp_path)
    _t, p = snap_files(tmp_path, recs, tips)
    forbid_live(monkeypatch)
    code, out, _table = check(repo, base, capsys, "--servbot-tips", p, rule="23")
    assert code == 2 and "--servbot-tips needs --servbot-state" in out


@pytest.mark.parametrize("how", ["hang", "fail", "{}"])
def test_an_unreadable_tip_listing_is_an_error_never_no_tips(tmp_path, monkeypatch, how):
    """m7-tiplookup20a: a tip listing that hangs, fails or is no list raises, so the live read keeps the reason (its rows stay LIVE, as
    test_harden4_row1_unreadable_tips_... shows) and a job snapshot is not taken. The stand-in really hangs; only the wait is shortened."""
    (tmp_path / "servbot").mkdir()
    (tmp_path / "servbot/__main__.py").write_text(f"""import sys, time
if sys.argv[1] == "ls":
    print("[]")
elif {how!r} == "hang":
    time.sleep(60)
elif {how!r} == "fail":
    print("[]")
    sys.exit("servbot: database is locked")
else:
    print({how!r})
""")
    monkeypatch.setattr(namepreflight, "SERVBOT_DIR", str(tmp_path))
    run, asked = subprocess.run, []

    def short(cmd, **kw):
        asked.append(kw["timeout"])
        kw["timeout"] = 1 if how == "hang" and "tip" in cmd else 30
        return run(cmd, **kw)
    monkeypatch.setattr(namepreflight.subprocess, "run", short)
    with pytest.raises(namepreflight.Error, match="servbot"):
        namepreflight.servbot_tips()
    tasks, err, tips, tips_err = namepreflight.claim_state(argparse.Namespace())
    assert (tasks, err, tips) == ([], None, []) and tips_err and asked == [300] * 3
    sys.path.insert(0, str(Path(namepreflight.__file__).resolve().parent / "mjs"))
    import namepreflight_job
    with pytest.raises(namepreflight.Error, match="servbot"):
        namepreflight_job.snapshot_now()
