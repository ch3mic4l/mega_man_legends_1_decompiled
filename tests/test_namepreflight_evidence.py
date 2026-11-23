"""tools/namepreflight.py --evidence: the stale-claim rule's verdicts on throwaway repositories with a fake Servbot (no game data)."""
import datetime
import subprocess
import sys
from pathlib import Path

import pytest

sys.path.insert(0, str(Path(__file__).resolve().parent.parent / "tools"))
sys.path.insert(0, str(Path(__file__).resolve().parent))
import namepreflight  # noqa: E402
from test_namepreflight import FILE, make_repo, rename, run, write  # noqa: E402

NEW = datetime.datetime(2026, 11, 20).timestamp()  # after the queue log start (2026-10-23)
OLD = datetime.datetime(2026, 10, 10).timestamp()  # before it
ROW = ("lane1", "m7-families5 r1: st05/text_80110D38.c 80111898 actor", "in review")


def task(tid, state="done", created=NEW, of=None, note=None):
    return {"id": tid, "state": state, "created": created, "finished": created + 3600, "of": of, "note": note}


def subdir(tmp_path):
    """A second fixture repository's parent directory."""
    d = tmp_path / "b"
    d.mkdir()
    return d


@pytest.fixture
def servbot(monkeypatch):
    tasks = []
    monkeypatch.setattr(namepreflight, "servbot_tasks", lambda: list(tasks))
    return tasks


def master_commit(repo, subject, merge=False):
    """A commit on master with SUBJECT (a real --no-ff merge of a side branch when MERGE), then back to swfix."""
    run(repo, "checkout", "-q", "master")
    if merge:
        run(repo, "checkout", "-q", "-b", "side")
        write(repo, "docs/side.txt", subject + "\n")
        run(repo, "add", "-A")
        run(repo, "commit", "-q", "-m", "side work")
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
    assert "master: no commit subject names `families5`" in table[0]
    assert out.rstrip().endswith("namepreflight: LIVE 1 claim row(s) over renamed files (4 file(s); 1 LIVE)")


def test_m7_prefix_and_plain_subjects_count(tmp_path, capsys, servbot):
    repo, _ = make_repo(tmp_path, ROW)
    servbot.append(task("mml-m7-families5-r1"))
    master_commit(repo, "[docs] m7-families50 r1: claims")
    sha = master_commit(repo, "[sym] m7-families5 r1: three names")
    base = step0(repo)
    rename(repo)
    code, out, table = check(repo, base, capsys)
    assert code == 0, out
    assert verdicts(table) == ["**released**"]
    assert f"master {sha[:10]}" in table[0]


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
    assert "open fix rounds: `mml-m7-families5fix2-r1` (running)" in table[0]
    assert "families50fix" not in table[0] and "fix3" not in table[0]


def test_done_but_not_on_master_is_live(tmp_path, capsys, servbot):
    repo, base = make_repo(tmp_path, ROW)
    servbot.append(task("mml-m7-families5-r1"))
    rename(repo)
    code, _out, table = check(repo, base, capsys)
    assert code == 1
    assert verdicts(table) == ["**LIVE**"]
    assert "master: no commit subject names `families5`" in table[0]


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
    sha = master_commit(repo, "[docs] claims: m7-card-t9m (the slot-2 path)")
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
    master_commit(repo, "[docs] claims: m7-card-t9m (the slot-2 path)")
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


def test_own_lane_running_task_is_not_counted(tmp_path, capsys, servbot):
    repo, base = make_repo(tmp_path, ("swfix", "m7-namesw2 r1: st05/text_80110D38.c", "in progress"))
    servbot.append(task("mml-m7-namesw2-r1", "running"))
    rename(repo)
    code, _out, table = check(repo, base, capsys)
    assert code == 0 and verdicts(table) == ["**own-lane**"]
    assert "own running work" in table[0]


def late_repo(tmp_path, servbot, conflict=False):
    repo, base = make_repo(tmp_path, ROW)
    servbot.append(task("mml-m7-families5-r1"))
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
    assert "clause (iii) needs `--late`" in table[0]
    code, out, table = check(repo, base, capsys, "--late")
    assert code == 0, out
    assert verdicts(table) == ["**late-release**"]
    merge = run(repo, "rev-parse", "HEAD")
    assert f"Step 0 merge {merge[:10]} brings it in, clean in the file" in table[0]


def test_late_release_with_a_conflict_is_live(tmp_path, capsys, servbot):
    repo, base = late_repo(tmp_path, servbot, conflict=True)
    code, _out, table = check(repo, base, capsys, "--late")
    assert code == 1 and verdicts(table) == ["**LIVE**"]
    assert "CONFLICT in the file" in table[0]


def test_late_release_not_merged_in_is_live(tmp_path, capsys, servbot):
    repo, base = make_repo(tmp_path, ROW)
    servbot.append(task("mml-m7-families5-r1"))
    rename(repo)
    master_commit(repo, "Merge lane1 at abc: lane1 families5", merge=True)  # on master, but never merged into swfix
    code, _out, table = check(repo, base, capsys, "--late")
    assert code == 1 and "is not an ancestor of the tip" in table[0]


def test_unclaimed_and_exit_codes(tmp_path, capsys, servbot, monkeypatch):
    repo, base = make_repo(tmp_path)
    rename(repo)
    code, out, table = check(repo, base, capsys)
    assert code == 0 and table == [] and "Unclaimed renamed files" in out
    assert namepreflight.main([f"{base}..HEAD", "--repo", str(repo), "--late"]) == 2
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
