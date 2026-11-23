"""tools/namepreflight.py --evidence: the stale-claim rule's verdicts on throwaway repositories with a fake Servbot (no game data)."""
import datetime
import subprocess
import sys
from pathlib import Path

import pytest

sys.path.insert(0, str(Path(__file__).resolve().parent.parent / "tools"))
sys.path.insert(0, str(Path(__file__).resolve().parent))
import namepreflight  # noqa: E402
from test_namepreflight import FILE, claims, make_repo, rename, run, write  # noqa: E402

NEW = datetime.datetime(2026, 11, 20).timestamp()  # after the queue log start (2026-10-23)
OLD = datetime.datetime(2026, 10, 10).timestamp()  # before it
ROW = ("lane1", "m7-families5 r1: st05/text_80110D38.c 80111898 actor", "in review")


def task(tid, state="done", created=NEW, of=None, note=None):
    return {"id": tid, "state": state, "created": created, "started": created + 60, "finished": created + 3600, "of": of,
            "note": note}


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


def check(repo, base, capsys, *extra):
    code = namepreflight.main([f"{base}..HEAD", "--repo", str(repo), "--lane", "swfix", "--evidence", *extra])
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
    repo, _ = make_repo(tmp_path, ("3", "m7-card-t9m: st05/text_80110D38.c path", "done 2026-10-11 (merged)"))
    sha = master_commit(repo, "Merge lane3 at abc: m7-card-t9m (the slot-2 path)", merge=True)
    base = step0(repo)
    rename(repo)
    code, out, table = check(repo, base, capsys)
    assert code == 0, out
    assert verdicts(table) == ["**pre-log**"]
    assert "servbot: no task `card-t9m`" in table[0] and f"master {sha[:10]}" in table[0]
    assert "the row says done/merged/released" in table[0]


def test_pre_log_known_old_task_row_merged(tmp_path, capsys, servbot):
    repo, _ = make_repo(tmp_path, ("lane1", "m7-families5: st05/text_80110D38.c", "merged at 1234"))
    servbot.append(task("mml-m7-families5", created=OLD))
    master_commit(repo, "Merge lane1: m7-families5", merge=True)
    base = step0(repo)
    rename(repo)
    code, _out, table = check(repo, base, capsys)
    assert code == 0 and verdicts(table) == ["**pre-log**"]


def test_pre_log_row_not_done_is_live(tmp_path, capsys, servbot):
    repo, _ = make_repo(tmp_path, ("3", "m7-card-t9m: st05/text_80110D38.c path", "in progress"))
    master_commit(repo, "Merge lane3 at abc: m7-card-t9m (the slot-2 path)", merge=True)
    base = step0(repo)
    rename(repo)
    code, _out, table = check(repo, base, capsys)
    assert code == 1 and verdicts(table) == ["**LIVE**"]
    assert "the row does not say done, merged or released" in table[0]


def test_pre_log_without_master_subject_is_live(tmp_path, capsys, servbot):
    repo, base = make_repo(tmp_path, ("3", "m7-card-t9m: st05/text_80110D38.c path", "done"))
    rename(repo)
    code, _out, table = check(repo, base, capsys)
    assert code == 1 and verdicts(table) == ["**LIVE**"]


def test_own_lane(tmp_path, capsys, servbot):
    repo, base = make_repo(tmp_path, ("swfix", "m7-namesw1 r1: st05/text_80110D38.c", "done 2026-11-21"))
    servbot.append(task("mml-m7-namesw1-r1"))
    rename(repo)
    code, _out, table = check(repo, base, capsys)
    assert code == 0 and verdicts(table) == ["**own-lane**"]
    assert "clause (i): done, no open fix round" in table[0]


def test_own_lane_current_task_is_not_counted(tmp_path, capsys, servbot):
    # this task's own claim row, named by --task (P2 #6: an explicit task identity), is its licence to rename there
    repo, base = make_repo(tmp_path, ("swfix", "m7-namesw2 r1: st05/text_80110D38.c", "in progress"))
    servbot.append(task("mml-m7-namesw2-r1", "running"))
    rename(repo)
    code, _out, table = check(repo, base, capsys, "--task", "mml-m7-namesw2-r1")
    assert code == 0 and verdicts(table) == ["**own-lane**"]
    assert "this task's own claim (`--task mml-m7-namesw2-r1`)" in table[0]


FIXTASK = "mml-m7-namesw9fix-r1"  # the fix round that relies on clause (iii)


def late_repo(tmp_path, servbot, conflict=False):
    repo, base = make_repo(tmp_path, ROW)
    servbot += [task("mml-m7-families5-r1"), task(FIXTASK, "running")]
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
    code, out, table = check(repo, base, capsys, "--late", merge, "--task", FIXTASK)
    assert code == 0, out
    assert verdicts(table) == ["**late-release**"]
    assert f"Step 0 merge {merge[:10]} brings it in, clean in `{FILE}`" in table[0]
    code, _out, table = check(repo, base, capsys, "--late", merge)  # without --task the merge is bound to no fix round
    assert code == 1 and "clause (iii) needs `--task`" in table[0]


def test_late_release_with_a_conflict_is_live(tmp_path, capsys, servbot):
    repo, base = late_repo(tmp_path, servbot, conflict=True)
    code, _out, table = check(repo, base, capsys, "--late", "HEAD", "--task", FIXTASK)
    assert code == 1 and verdicts(table) == ["**LIVE**"]
    assert f"CONFLICT in `{FILE}`" in table[0]


def test_late_release_not_merged_in_is_live(tmp_path, capsys, servbot):
    repo, base = make_repo(tmp_path, ROW)
    servbot.append(task("mml-m7-families5-r1"))
    rename(repo)
    master_commit(repo, "Merge lane1 at abc: lane1 families5", merge=True)  # on master, but never merged into swfix
    code, _out, table = check(repo, base, capsys, "--late", "HEAD", "--task", FIXTASK)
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
    master_commit(repo, "[docs] Claim st05/text_80110D38.c for m7-families5")
    base = step0(repo)
    rename(repo)
    code, _out, table = check(repo, base, capsys)
    assert code == 1 and verdicts(table) == ["**LIVE**"]
    assert "is not on master" in table[0]
    # the announcement alone (no lane commit anywhere) is no landing either
    repo2, _ = make_repo(subdir(tmp_path), ROW)
    master_commit(repo2, "[docs] Claim st05/text_80110D38.c for m7-families5")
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
    scope = "m7-oldtask: st05/text_80110D38.c"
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
    servbot += [task("mml-m7-families5-r1"), task(FIXTASK, "running")]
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
    code, _out, table = check(repo, base, capsys, "--late", step, "--task", FIXTASK)
    assert code == 1 and f"{step[:10]} does not bring the landing" in table[0]
    code, _out, table = check(repo, base, capsys, "--late", topic, "--task", FIXTASK)
    assert code == 1 and f"{topic[:10]} is not a master merge" in table[0]


def test_p2_4_step0_before_the_fix_round_started_is_live(tmp_path, capsys, servbot):
    repo, base = late_repo(tmp_path, servbot)
    servbot[:] = [task("mml-m7-families5-r1"), task(FIXTASK, "running", created=datetime.datetime(2030, 1, 1).timestamp())]
    code, _out, table = check(repo, base, capsys, "--late", "HEAD", "--task", FIXTASK)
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
    ([task("mml-m7-namesw1-r1")], True),                                         # done, no fix round: clause (i)
])
def test_p2_6_own_lane_needs_done_and_no_open_fix(tmp_path, capsys, servbot, tasks, ok):
    repo, base = make_repo(tmp_path, ("swfix", "m7-namesw1 r1: st05/text_80110D38.c", "done 2026-11-21"))
    servbot += tasks
    rename(repo)
    code, _out, table = check(repo, base, capsys)
    assert verdicts(table) == (["**own-lane**"] if ok else ["**LIVE**"]) and code == (0 if ok else 1)


def test_p2_6_own_fix_round_is_not_its_own_open_fix(tmp_path, capsys, servbot):
    # the fix round running now (--task) does not hold its own parent's clause (i) open
    repo, base = make_repo(tmp_path, ("swfix", "m7-namesw1 r1: st05/text_80110D38.c", "done 2026-11-21"))
    servbot += [task("mml-m7-namesw1-r1"), task("mml-m7-namesw1fix-r1", "running")]
    rename(repo)
    code, _out, table = check(repo, base, capsys, "--task", "mml-m7-namesw1fix-r1")
    assert code == 0 and verdicts(table) == ["**own-lane**"] and "open fix rounds: none" in table[0]


@pytest.mark.parametrize("state", ["not merged; awaiting review", "not done", "unreleased", "done? no",
                                   "merged, awaiting review", "never merged", "released partly", "un-done"])
def test_p2_7_negative_row_status_fails_pre_log(tmp_path, capsys, servbot, state):
    repo, _ = make_repo(tmp_path, ("3", "m7-card-t9m: st05/text_80110D38.c path", state))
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
    repo, base = make_repo(tmp_path, ("3", "m7-card-t9m: st05/text_80110D38.c path", "in review"))
    rename(repo)
    run(repo, "checkout", "-q", "master")
    claims(repo, ("3", "m7-card-t9m: st05/text_80110D38.c path", "done 2026-11-22"))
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
