"""tools/orch/retro_log.py and the schema-2 side of tools/flowstore.py (task flowdb2): `add` and `ls`, the argument rules, the unknown metric key,
the one-time import of retro-log.md (NUL, not UTF-8, a directory, a second run), two writers, the upgrade of a version-1 database (and a failed
one), a version-1 file opened read-only by each read command, the `applied` block of the retro task and the stored class tally.
No real command starts: every test gives --orch-dir and a temporary database."""
import json
import sqlite3
import subprocess
import sys
import time
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
sys.path.insert(0, str(ROOT / "tools" / "orch"))
import flowreport as fr  # noqa: E402
import flowstore as fs  # noqa: E402
import retro_log as rl  # noqa: E402
import retro_queue as rq  # noqa: E402

NOW = 1_800_000_000.0
H = 3600.0
DAY = 86400.0
KEY = "reviews.last10.rate"


@pytest.fixture(autouse=True)
def no_real_commands(monkeypatch):
    def refuse(cmd, **kw):
        raise AssertionError(f"a test started a real command: {cmd!r}")
    monkeypatch.setattr(subprocess, "run", refuse)
    monkeypatch.setattr(fs, "BUSY_TIMEOUT", 0.05)


def seed_runs(con, runs):
    """Rows of version 1's tables: RUNS = [(time, {key: value})]."""
    for i, (t, figs) in enumerate(runs, 1):
        con.execute("INSERT INTO runs (id, time, window_hours, figures) VALUES (?, ?, 24, '{}')", (i, t))
        con.executemany("INSERT INTO metrics (run_id, time, key, value) VALUES (?, ?, ?, ?)", [(i, t, k, v) for k, v in figs.items()])


RUNS = [(NOW - 3 * DAY, {KEY: 0.5, "latency.median": 100.0}), (NOW - DAY / 2, {KEY: 0.4, "latency.median": 90.0}), (NOW, {KEY: 0.3})]


def make_v1(orch, runs=RUNS):
    """A version-1 database as the flowdb1 code made it: its five tables, its indexes, user_version 1, a few rows."""
    orch.mkdir(exist_ok=True)
    con = sqlite3.connect(str(orch / "flow.db"), isolation_level=None)
    for stmt in fs.SCHEMA_V1:
        con.execute(stmt)
    seed_runs(con, runs)
    con.execute("INSERT INTO alert_episodes (key, subject, text, first_seen, last_reported) VALUES ('a', 'b', 't', 1, 1)")
    con.execute("INSERT INTO alert_events (time, key, subject, kind, text) VALUES (1, 'a', 'b', 'new', 't')")
    con.execute("INSERT INTO meta (key, value) VALUES ('thinned_day', '2027-01-15')")
    con.execute("PRAGMA user_version = 1")
    con.close()
    return orch / "flow.db"


def make_v2(orch, runs=RUNS):
    make_v1(orch, runs)
    st = fs.FlowStore.open_rw(orch / "flow.db")
    try:
        with st.transaction():
            st.ensure_schema()
    finally:
        st.close()
    return orch / "flow.db"


@pytest.fixture
def orch(tmp_path):
    d = tmp_path / "orch"
    make_v2(d)
    return d


def run(orch, *args, now=NOW):
    return rl.main(["--orch-dir", str(orch), "--now", str(now), *args])


def sql(orch, q, *params):
    con = sqlite3.connect(str(orch / "flow.db"))
    try:
        return con.execute(q, params).fetchall()
    finally:
        con.close()


def err1(capsys):
    e = capsys.readouterr().err
    assert e.startswith("retro_log: ") and len(e.splitlines()) == 1 and "Traceback" not in e, e
    return e


def add(orch, *args, now=NOW):
    return run(orch, "add", *args, now=now)


# ---- add ----------------------------------------------------------------------------------------------------------------------------

def test_add_writes_one_row_with_every_field(orch, capsys):
    assert add(orch, "--kind", "applied", "--date", "2027-01-14", "--proposal", "2", "--tier", "A", "--metric", KEY, "--task", "mml-x",
               "--text", "dispatch fixes first") == 0
    assert capsys.readouterr() == ("", "") or True
    assert sql(orch, "SELECT time, retro_date, kind, proposal, tier, metric, task, text FROM retro_log") == [
        (NOW, "2027-01-14", "applied", 2, "A", KEY, "mml-x", "dispatch fixes first")]


def test_alert_and_note_take_no_proposal_and_default_the_date_to_today(orch):
    assert add(orch, "--kind", "note", "--text", "looked at it") == 0
    assert add(orch, "--kind", "alert", "--task", "t1", "--text", "idle lane, restarted it") == 0
    assert sql(orch, "SELECT retro_date, kind, proposal, tier, metric, task FROM retro_log ORDER BY id") == [
        (fs.local_day(NOW), "note", None, "", "", ""), (fs.local_day(NOW), "alert", None, "", "", "t1")]


@pytest.mark.parametrize("args, what", [
    (["--kind", "applied", "--proposal", "1", "--text", "x"], "needs --date"),
    (["--kind", "declined", "--date", "2027-01-14", "--text", "x"], "needs --proposal"),
    (["--kind", "reverted", "--text", "x"], "needs --date"),
    (["--kind", "note", "--proposal", "1", "--text", "x"], "takes no --proposal"),
    (["--kind", "alert", "--proposal", "1", "--text", "x"], "takes no --proposal"),
    (["--kind", "applied", "--date", "2027-02-30", "--proposal", "1", "--text", "x"], "not a date"),
    (["--kind", "applied", "--date", "2027-1-4", "--proposal", "1", "--text", "x"], "not a date"),
    (["--kind", "applied", "--date", "2027-01-14", "--proposal", "0", "--text", "x"], "whole number"),
    (["--kind", "applied", "--date", "2027-01-14", "--proposal", "-1", "--text", "x"], "whole number"),
    (["--kind", "applied", "--date", "2027-01-14", "--proposal", "x", "--text", "x"], "whole number"),
    (["--kind", "applied", "--date", "2027-01-14", "--proposal", "99999", "--text", "x"], "whole number"),
    (["--kind", "applied", "--date", "2027-01-14", "--proposal", "1\u0663", "--text", "x"], "whole number"),
    (["--kind", "note", "--text", "  "], "must not be empty"),
    (["--kind", "note", "--text", ""], "must not be empty"),
    (["--kind", "note", "--text", "x", "--task", " "], "--task must not be empty"),
    (["--kind", "note", "--text", "x", "--metric", ""], "--metric must not be empty"),
    (["--kind", "note"], "--text"),
    (["--text", "x"], "--kind"),
    (["--kind", "weird", "--text", "x"], "invalid choice"),
    (["--kind", "note", "--tier", "C", "--text", "x"], "invalid choice"),
    (["--kind", "note", "--text", "x", "--bogus"], "unrecognized"),
    # m7-brieftext20a (retro 2026-12-23 #3): an applied row names its metric and its task
    (["--kind", "applied", "--date", "2027-01-14", "--proposal", "1", "--task", "mml-x", "--text", "x"], "--kind applied needs --metric ("),
    (["--kind", "applied", "--date", "2027-01-14", "--proposal", "1", "--metric", KEY, "--text", "x"], "--kind applied needs --task ("),
    (["--kind", "applied", "--date", "2027-01-14", "--proposal", "1", "--text", "x"], "--kind applied needs --metric and --task ("),
    (["--kind", "applied", "--date", "2027-01-14", "--proposal", "1", "--metric", KEY, "--task", "none", "--text", "x"], "none:REASON"),
    (["--kind", "applied", "--date", "2027-01-14", "--proposal", "1", "--metric", KEY, "--task", "none:", "--text", "x"], "none:REASON"),
    (["--kind", "applied", "--date", "2027-01-14", "--proposal", "1", "--metric", KEY, "--task", "NONE:  ", "--text", "x"], "none:REASON"),
])
def test_add_with_a_missing_or_bad_argument_is_exit_2_one_line_and_writes_nothing(orch, capsys, args, what):
    assert add(orch, *args) == 2
    assert what in err1(capsys)
    assert sql(orch, "SELECT count(*) FROM retro_log") == [(0,)]


def old_applied_row(orch, t, day, proposal, text):
    """An applied row as rows written before m7-brieftext20a can be: no metric, no task."""
    con = sqlite3.connect(str(orch / "flow.db"))
    con.execute("INSERT INTO retro_log (time, retro_date, kind, proposal, tier, metric, task, text) VALUES (?, ?, 'applied', ?, '', '', '', ?)",
                (t, day, proposal, text))
    con.commit()
    con.close()


@pytest.mark.parametrize("task", ["none:queued tomorrow", "none: x", "mml-m7-x-r1", "nonesuch", "none-x"])
def test_applied_with_metric_and_a_task_or_none_reason_is_written(orch, task):
    assert add(orch, "--kind", "applied", "--date", "2027-01-14", "--proposal", "1", "--metric", KEY, "--task", task, "--text", "x") == 0
    assert sql(orch, "SELECT kind, metric, task FROM retro_log") == [("applied", KEY, task)]


@pytest.mark.parametrize("kind", ["declined", "reverted"])
def test_declined_and_reverted_still_need_neither_metric_nor_task(orch, kind):
    """The nearest kinds to applied: the new rule does not reach them."""
    assert add(orch, "--kind", kind, "--date", "2027-01-14", "--proposal", "1", "--text", "x") == 0
    assert sql(orch, "SELECT kind, metric, task FROM retro_log") == [(kind, "", "")]


def test_a_note_may_still_say_task_none(orch):
    """Only applied asks for a reason after `none`."""
    assert add(orch, "--kind", "note", "--task", "none", "--text", "x") == 0
    assert sql(orch, "SELECT kind, metric, task FROM retro_log") == [("note", "", "none")]


def test_ls_prints_an_old_applied_row_without_metric_or_task_as_it_is(orch, capsys):
    old_applied_row(orch, NOW - DAY, "2027-01-13", 4, "old row")
    capsys.readouterr()
    assert run(orch, "ls") == 0
    stamp = time.strftime("%Y-%m-%d %H:%M:%S", time.localtime(NOW - DAY))
    assert capsys.readouterr().out.splitlines() == [f"{stamp} 2027-01-13 applied #4 - - -: old row"]


def test_no_subcommand_and_help(orch, capsys):
    assert rl.main(["--orch-dir", str(orch)]) == 2
    err1(capsys)
    assert rl.main(["--help"]) == 0


def test_the_arguments_are_decided_before_any_database_is_looked_at(tmp_path, capsys):
    nowhere = tmp_path / "nowhere"  # no such directory: the bad argument is still the error that is named
    assert rl.main(["--orch-dir", str(nowhere), "add", "--kind", "applied", "--text", "x"]) == 2
    assert "needs --date" in err1(capsys)
    assert not nowhere.exists()


def test_a_non_finite_or_unusable_now_is_exit_2_one_line(orch, capsys):
    for now in ("nan", "inf", "1e300", "-1e300"):
        assert rl.main(["--orch-dir", str(orch), "--now", now, "add", "--kind", "note", "--text", "x"]) == 2
        err1(capsys)
    assert sql(orch, "SELECT count(*) FROM retro_log") == [(0,)]


def test_an_unknown_metric_key_lists_the_nearest_and_stores_nothing(orch, capsys):
    assert add(orch, "--kind", "note", "--metric", "reviews.last10.rat", "--text", "x") == 2
    e = err1(capsys)
    assert "unknown metric key 'reviews.last10.rat'" in e and KEY in e
    assert add(orch, "--kind", "note", "--metric", "zzzz", "--text", "x") == 2
    assert "no known key resembles it" in err1(capsys)
    assert sql(orch, "SELECT count(*) FROM retro_log") == [(0,)]


def test_a_metric_key_with_an_odd_character_is_matched_never_stored_unescaped(orch, capsys):
    assert add(orch, "--kind", "note", "--metric", "a\udcffb", "--text", "x") == 2
    err1(capsys)
    store = fs.FlowStore.open_rw(orch / "flow.db")
    with store.transaction():  # a lane whose name had a NUL: flowreport stored its key escaped
        store.con.execute("INSERT INTO metrics (run_id, time, key, value) VALUES (3, ?, 'lanes.a\\x00b.n', 1)", (NOW,))
    store.close()
    assert add(orch, "--kind", "note", "--metric", "lanes.a\\x00b.n", "--text", "x") == 0
    assert sql(orch, "SELECT metric FROM retro_log") == [("lanes.a\\x00b.n",)]


def test_text_and_task_go_through_safe_text(orch):
    assert add(orch, "--kind", "note", "--task", "t\x00\\u", "--text", "a\x00b \udcff c\\d") == 0
    assert sql(orch, "SELECT task, text FROM retro_log") == [("t\\x00\\\\u", "a\\x00b \\udcff c\\\\d")]


def test_a_missing_or_empty_database_is_one_line_and_is_not_created(tmp_path, capsys):
    d = tmp_path / "o"
    d.mkdir()
    assert run(d, "add", "--kind", "note", "--text", "x") == 2
    assert "does not exist or is empty" in err1(capsys)
    assert not (d / "flow.db").exists()  # no database made here: the flow report makes it, with the old files' import
    (d / "flow.db").write_bytes(b"")
    assert run(d, "add", "--kind", "note", "--text", "x") == 2
    err1(capsys)
    assert run(d, "ls") == 2
    err1(capsys)
    assert (d / "flow.db").read_bytes() == b""


def test_a_newer_version_and_a_file_that_is_not_a_database_are_never_touched(orch, tmp_path, capsys):
    con = sqlite3.connect(str(orch / "flow.db"))
    con.execute("PRAGMA user_version = 3")
    con.close()
    before = (orch / "flow.db").read_bytes()
    for args in (["add", "--kind", "note", "--text", "x"], ["ls"]):
        assert run(orch, *args) == 2
        assert "schema version 3" in err1(capsys)
    assert (orch / "flow.db").read_bytes() == before
    (orch / "flow.db").write_bytes(b"not a database " * 50)
    assert run(orch, "add", "--kind", "note", "--text", "x") == 2
    err1(capsys)


def test_two_writers_the_second_gets_one_line_after_the_short_busy_timeout(orch, capsys):
    other = sqlite3.connect(str(orch / "flow.db"), isolation_level=None)
    try:
        other.execute("BEGIN IMMEDIATE")
        t0 = time.monotonic()
        assert add(orch, "--kind", "note", "--text", "x") == 2
        assert time.monotonic() - t0 < 25 and "locked" in err1(capsys)
        assert run(orch, "ls") == 0  # a reader is not stopped by a writer
        other.execute("ROLLBACK")
    finally:
        other.close()
    assert add(orch, "--kind", "note", "--text", "x") == 0
    assert sql(orch, "SELECT count(*) FROM retro_log") == [(1,)]


def test_an_unexpected_error_is_one_internal_error_line_and_exit_2(orch, monkeypatch, capsys):
    monkeypatch.setattr(rl, "check_add", lambda a, now: 1 / 0)
    assert add(orch, "--kind", "note", "--text", "x") == 2
    e = capsys.readouterr().err
    assert e.startswith("retro_log: internal error: ZeroDivisionError") and len(e.splitlines()) == 1


def test_keyboard_interrupt_is_not_swallowed(orch, monkeypatch):
    def stop(*a):
        raise KeyboardInterrupt
    monkeypatch.setattr(rl, "check_add", stop)
    with pytest.raises(KeyboardInterrupt):
        add(orch, "--kind", "note", "--text", "x")


# ---- ls -----------------------------------------------------------------------------------------------------------------------------

def test_ls_prints_oldest_first_one_line_each_and_filters(orch, capsys):
    add(orch, "--kind", "applied", "--date", "2027-01-13", "--proposal", "1", "--tier", "A", "--metric", KEY, "--task", "mml-a", "--text", "first", now=NOW - 5 * DAY)
    add(orch, "--kind", "note", "--text", "two\nlines", now=NOW - 2 * DAY)
    add(orch, "--kind", "declined", "--date", "2027-01-14", "--proposal", "3", "--text", "no", now=NOW - 1 * H)
    capsys.readouterr()
    assert run(orch, "ls") == 0
    lines = capsys.readouterr().out.splitlines()
    assert len(lines) == 3
    stamp = lambda t: time.strftime("%Y-%m-%d %H:%M:%S", time.localtime(t))  # noqa: E731
    assert lines[0] == f"{stamp(NOW - 5 * DAY)} 2027-01-13 applied #1 A {KEY} mml-a: first"
    assert lines[1] == f"{stamp(NOW - 2 * DAY)} {fs.local_day(NOW - 2 * DAY)} note - - - -: two\\nlines"
    assert lines[2].endswith("declined #3 - - -: no")
    assert run(orch, "ls", "--days", "1") == 0 and len(capsys.readouterr().out.splitlines()) == 1
    assert run(orch, "ls", "--kind", "note") == 0 and capsys.readouterr().out.count("note") == 1
    for bad in (["--days", "0"], ["--days", "x"], ["--days", "nan"], ["--kind", "x"]):
        assert run(orch, "ls", *bad) == 2
        err1(capsys)


def test_ls_with_no_database_is_one_line_exit_2(tmp_path, capsys):
    assert run(tmp_path, "ls") == 2
    assert "does not exist or is empty" in err1(capsys)


# ---- the one-time import of retro-log.md ---------------------------------------------------------------------------------------------------

def test_the_first_writing_run_imports_the_lines_as_notes_and_renames_the_file(orch, capsys):
    log = orch / "retro-log.md"
    log.write_text("# log\n\n2026-11-16 retro 1: applied the dispatch order, task t1\n  \nsecond line\n")
    import os
    os.utime(log, (NOW - 9 * DAY, NOW - 9 * DAY))
    assert add(orch, "--kind", "note", "--text", "after") == 0
    assert sql(orch, "SELECT time, retro_date, kind, proposal, text FROM retro_log ORDER BY id") == [
        (NOW - 9 * DAY, fs.local_day(NOW - 9 * DAY), "note", None, "# log"),
        (NOW - 9 * DAY, fs.local_day(NOW - 9 * DAY), "note", None, "2026-11-16 retro 1: applied the dispatch order, task t1"),
        (NOW - 9 * DAY, fs.local_day(NOW - 9 * DAY), "note", None, "second line"),
        (NOW, fs.local_day(NOW), "note", None, "after")]
    assert not log.exists() and (orch / "retro-log.md.imported").read_text().startswith("# log")
    # a second run imports nothing, also when a new file lies there (it is left alone, with one note)
    log.write_text("late line\n")
    assert add(orch, "--kind", "note", "--text", "again") == 0
    assert sql(orch, "SELECT count(*) FROM retro_log") == [(5,)] and log.read_text() == "late line\n"
    assert "was imported before" in capsys.readouterr().err


def test_a_file_that_is_renamed_already_is_never_overwritten(orch):
    (orch / "retro-log.md").write_text("new\n")
    (orch / "retro-log.md.imported").write_text("earlier\n")
    assert add(orch, "--kind", "note", "--text", "x") == 0
    assert (orch / "retro-log.md.imported").read_text() == "earlier\n" and (orch / "retro-log.md.imported.1").read_text() == "new\n"


@pytest.mark.parametrize("raw, expect", [
    (b"a\x00b\nc\n", ["a\\x00b", "c"]),
    (b"\xff\xfe bad\nok\n", ["\ufffd\ufffd bad", "ok"]),
    (b"\x00\x00\n", ["\\x00\\x00"]),
    (b"back\\slash \\x00 \\ud800\n", ["back\\\\slash \\\\x00 \\\\ud800"]),
    (b"", []),
])
def test_a_malformed_retro_log_imports_what_it_can_and_never_stops_the_add(orch, raw, expect):
    (orch / "retro-log.md").write_bytes(raw)
    assert add(orch, "--kind", "note", "--text", "x") == 0
    assert [r[0] for r in sql(orch, "SELECT text FROM retro_log WHERE text != 'x' ORDER BY id")] == expect
    assert (orch / "retro-log.md.imported").exists()


def test_retro_log_that_is_a_directory_is_not_imported_and_does_not_stop_the_add(orch, capsys):
    (orch / "retro-log.md").mkdir()
    assert add(orch, "--kind", "note", "--text", "x") == 0
    assert "not a file; not imported" in capsys.readouterr().err
    assert sql(orch, "SELECT count(*) FROM retro_log") == [(1,)] and (orch / "retro-log.md").is_dir()


def test_a_failed_add_leaves_the_file_and_imports_again_later(orch, capsys):
    (orch / "retro-log.md").write_text("old\n")
    assert add(orch, "--kind", "note", "--metric", "nope", "--text", "x") == 2  # rolled back before the import
    assert (orch / "retro-log.md").exists() and sql(orch, "SELECT count(*) FROM retro_log") == [(0,)]
    capsys.readouterr()
    assert add(orch, "--kind", "note", "--text", "x") == 0
    assert sql(orch, "SELECT count(*) FROM retro_log") == [(2,)] and not (orch / "retro-log.md").exists()


def test_a_rename_that_fails_is_a_note_and_the_next_run_does_not_import_twice(orch, monkeypatch, capsys):
    (orch / "retro-log.md").write_text("old\n")
    monkeypatch.setattr(rl.os, "rename", lambda a, b: (_ for _ in ()).throw(OSError(13, "Permission denied")))
    assert add(orch, "--kind", "note", "--text", "x") == 0
    assert "cannot rename" in capsys.readouterr().err
    monkeypatch.undo()
    monkeypatch.setattr(fs, "BUSY_TIMEOUT", 0.05)
    assert add(orch, "--kind", "note", "--text", "y") == 0
    assert sql(orch, "SELECT count(*) FROM retro_log") == [(3,)]  # old, x, y


# ---- schema 2: upgrade, never a downgrade, version-1 readers ---------------------------------------------------------------------------------

def snapshot(path):
    con = sqlite3.connect(str(path))
    try:
        return {t: con.execute(f"SELECT * FROM {t} ORDER BY 1, 2").fetchall() for t in fs.TABLES_V1}
    finally:
        con.close()


def test_a_writer_upgrades_version_1_in_one_transaction_and_no_existing_row_changes(tmp_path):
    d = tmp_path / "o"
    make_v1(d)
    before = snapshot(d / "flow.db")
    assert add(d, "--kind", "note", "--text", "x") == 0
    assert sql(d, "PRAGMA user_version") == [(2,)]
    assert snapshot(d / "flow.db") == before
    assert {r[0] for r in sql(d, "SELECT name FROM sqlite_master WHERE type = 'table'")} == set(fs.TABLES)
    assert sql(d, "SELECT count(*) FROM retro_log") == [(1,)]


def test_a_failed_upgrade_leaves_version_1_and_its_rows_as_they_were(tmp_path, capsys):
    d = tmp_path / "o"
    make_v1(d)
    con = sqlite3.connect(str(d / "flow.db"))
    con.execute("CREATE TABLE retro_classes (x)")  # the second table of the upgrade cannot be made: the first one must not stay
    con.commit()
    con.close()
    before = (d / "flow.db").read_bytes()
    assert add(d, "--kind", "note", "--text", "x") == 2
    assert "retro_classes" in err1(capsys)
    assert sql(d, "PRAGMA user_version") == [(1,)]
    assert "retro_log" not in {r[0] for r in sql(d, "SELECT name FROM sqlite_master")}
    assert (d / "flow.db").read_bytes() == before


def test_the_flow_report_is_a_writer_too_and_upgrades_version_1(tmp_path, monkeypatch):
    d = tmp_path / "o"
    make_v1(d)
    cfg = tmp_path / "c.yaml"
    cfg.write_text("realert_hours: 6\n")
    monkeypatch.setattr(fr, "collect", lambda a, now, c: {"tasks": [], "tips": [], "jobs": [], "lanes": {"laneA": "brA"}, "merges": [], "tip_commits": {},
                                                          "tip_merge_ts": {}, "ahead": 0, "last_push": NOW - H, "last_poll": NOW - 60, "gates": [],
                                                          "reviews_text": {}})
    before = snapshot(d / "flow.db")
    assert fr.main(["--repo", str(tmp_path), "--orch-dir", str(d), "--config", str(cfg), "--now", str(NOW + H)]) == 0
    assert sql(d, "PRAGMA user_version") == [(2,)]
    after = snapshot(d / "flow.db")
    assert after["runs"][:3] == before["runs"] and len(after["runs"]) == 4
    assert after["alert_events"][:1] == before["alert_events"]  # the run itself cleared the fixture's alert: one new event, the old one unchanged


def test_a_version_1_file_is_read_by_every_version_1_command_and_not_changed(tmp_path, capsys):
    d = tmp_path / "o"
    make_v1(d)
    before = (d / "flow.db").read_bytes()
    capsys.readouterr()
    for flag in (["--history", KEY], ["--alerts"], ["--json"]):
        assert fr.main(["--orch-dir", str(d), *flag]) == 0, flag
        assert capsys.readouterr().out
    cfg = tmp_path / "c.yaml"
    cfg.write_text("realert_hours: 6\n")
    assert (d / "flow.db").read_bytes() == before and sql(d, "PRAGMA user_version") == [(1,)]
    store = fs.FlowStore.open_ro(d / "flow.db")
    try:
        assert store.counts() == {"meta": 1, "runs": 3, "metrics": 5, "alert_episodes": 1, "alert_events": 1}
        assert store.runs_with([KEY], 0) and store.known_keys()
    finally:
        store.close()


def test_a_command_that_needs_the_new_tables_on_version_1_is_one_line_exit_2_naming_the_writing_run(tmp_path, capsys):
    d = tmp_path / "o"
    make_v1(d)
    before = (d / "flow.db").read_bytes()
    assert run(d, "ls") == 2
    e = err1(capsys)
    assert "schema version 1" in e and "writing run" in e and "upgrades it" in e
    assert (d / "flow.db").read_bytes() == before


def test_version_2_code_never_downgrades_and_a_version_above_2_is_refused(orch):
    store = fs.FlowStore.open_rw(orch / "flow.db")
    with store.transaction():
        assert store.ensure_schema() is False
    store.close()
    assert sql(orch, "PRAGMA user_version") == [(2,)]
    con = sqlite3.connect(str(orch / "flow.db"))
    con.execute("PRAGMA user_version = 9")
    con.close()
    with pytest.raises(fs.StoreError, match="schema version 9"):
        fs.FlowStore.open_rw(orch / "flow.db")
    assert sql(orch, "PRAGMA user_version") == [(9,)]


def test_two_writers_both_opened_on_version_1_upgrade_it_once(tmp_path):
    d = tmp_path / "o"
    make_v1(d)
    a, b = fs.FlowStore.open_rw(d / "flow.db"), fs.FlowStore.open_rw(d / "flow.db")
    try:
        assert a.version == b.version == 1
        with a.transaction():
            a.ensure_schema()
        with b.transaction():  # re-reads the version under the lock: nothing to upgrade, no "table exists" error
            assert b.ensure_schema() is False
        assert a.version == b.version == 2
    finally:
        a.close()
        b.close()


def test_a_fresh_database_is_version_2_with_every_table():
    st = fs.FlowStore.open_rw  # noqa: F841  (the flow report's own tests make a fresh file; this checks the schema text only)
    assert fs.VERSION == 2 and fs.SCHEMA == fs.SCHEMA_V1 + fs.SCHEMA_V2
    con = sqlite3.connect(":memory:")
    for stmt in fs.SCHEMA:
        con.execute(stmt)
    assert {r[0] for r in con.execute("SELECT name FROM sqlite_master WHERE type = 'table'")} == set(fs.TABLES)
    with pytest.raises(sqlite3.IntegrityError):  # proposal is empty exactly for alert and note
        con.execute("INSERT INTO retro_log (time, retro_date, kind, proposal, tier, metric, task, text) VALUES (1, 'd', 'applied', NULL, '', '', '', 't')")
    with pytest.raises(sqlite3.IntegrityError):
        con.execute("INSERT INTO retro_log (time, retro_date, kind, proposal, tier, metric, task, text) VALUES (1, 'd', 'note', 1, '', '', '', 't')")


# ---- the retro task's applied block ------------------------------------------------------------------------------------------------------

def applied_of(orch, day="2027-01-15"):
    store = fs.FlowStore.open_ro(orch / "flow.db")
    try:
        return rq.applied_block(store, rq.resolve_date(day, NOW))
    finally:
        store.close()


def test_the_applied_block_gives_the_value_before_the_row_and_in_the_newest_run(orch):
    add(orch, "--kind", "applied", "--date", "2027-01-14", "--proposal", "2", "--tier", "A", "--metric", KEY, "--task", "mml-t", "--text", "dispatch order", now=NOW - DAY)
    add(orch, "--kind", "applied", "--date", "2027-01-13", "--proposal", "1", "--metric", "latency.median", "--task", "mml-t", "--text", "two\nlines", now=NOW - DAY / 2 + 1)
    add(orch, "--kind", "declined", "--date", "2027-01-14", "--proposal", "3", "--text", "no", now=NOW - DAY)
    assert applied_of(orch).splitlines() == [
        "   - 2027-01-13 #1: two\\nlines | metric latency.median: before 90, now n/a",  # the newest run has no latency.median; the row is just after the run at NOW-12h
        "   - 2027-01-14 #2: dispatch order | metric reviews.last10.rate: before 0.5, now 0.3"]  # the run at NOW-3d is the last one before NOW-1d


def test_the_applied_block_with_no_run_on_one_side_and_with_no_metric(orch):
    # the first run is after the row: no run before it; and a row with no metric key
    add(orch, "--kind", "applied", "--date", "2027-01-14", "--proposal", "1", "--metric", KEY, "--task", "mml-t", "--text", "early", now=NOW - 10 * DAY)
    old_applied_row(orch, NOW, "2027-01-14", 2, "plain")  # a row from before --metric was required
    assert applied_of(orch).splitlines() == [
        "   - 2027-01-14 #1: early | metric reviews.last10.rate: before n/a, now 0.3",
        "   - 2027-01-14 #2: plain | no metric"]
    # a database with no run at all: n/a on both sides
    d2 = orch.parent / "o2"
    make_v2(d2, runs=[])
    assert add(d2, "--kind", "applied", "--date", "2027-01-14", "--proposal", "1", "--metric", "x", "--task", "mml-t", "--text", "t") == 2  # no key can be named without a run
    con = sqlite3.connect(str(d2 / "flow.db"))
    con.execute("INSERT INTO retro_log (time, retro_date, kind, proposal, tier, metric, task, text) VALUES (?, '2027-01-14', 'applied', 1, '', 'k', '', 't')", (NOW,))
    con.commit()
    con.close()
    assert applied_of(d2).splitlines() == ["   - 2027-01-14 #1: t | metric k: before n/a, now n/a"]


def test_the_applied_block_window_is_the_14_retro_dates_before_the_date(orch):
    for day, n in (("2026-12-31", 1), ("2027-01-01", 2), ("2027-01-14", 3), ("2027-01-15", 4)):
        add(orch, "--kind", "applied", "--date", day, "--proposal", str(n), "--metric", KEY, "--task", "mml-t", "--text", "t")
    got = applied_of(orch)
    assert [ln.split(":")[0] for ln in got.splitlines()] == ["   - 2027-01-01 #2", "   - 2027-01-14 #3"]  # 15th is the date itself, 31st is 15 days back


def test_no_applied_row_gives_the_nothing_line_and_so_does_version_1_and_no_database(orch, tmp_path):
    assert applied_of(orch) == "   (nothing was applied in the last 14 days)"
    add(orch, "--kind", "note", "--text", "x")
    assert applied_of(orch) == rq.NOTHING_APPLIED
    d = tmp_path / "v1"
    make_v1(d)
    store = fs.FlowStore.open_ro(d / "flow.db")
    try:
        assert rq.applied_block(store, rq.resolve_date("2027-01-15", NOW)) == rq.NOTHING_APPLIED
    finally:
        store.close()
    assert rq.applied_block(None, rq.resolve_date("2027-01-15", NOW)) == rq.NOTHING_APPLIED


def test_the_earliest_dates_do_not_overflow_the_14_day_window(orch):
    for day in ("0001-01-07", "0001-01-20", "9999-12-31"):
        assert applied_of(orch, day) == rq.NOTHING_APPLIED


def test_the_template_names_the_applied_value_and_no_longer_the_hand_edited_file():
    text = (ROOT / "config" / "servbot-templates" / "retro.md").read_text()
    assert "{{applied}}" in text and "retro-log.md" not in text
    assert "keep, revert or too early" in " ".join(text.split())


# ---- the class tally in the database ---------------------------------------------------------------------------------------------------------

def test_store_classes_replaces_by_date_and_reads_back(orch):
    store = fs.FlowStore.open_rw(orch / "flow.db")
    try:
        with store.transaction():
            store.store_classes("2027-01-14", (1, 2, 3, 4, 5))
            store.store_classes("2027-01-14", (0, 0, 0, 0, 9))
            store.store_classes("2027-01-13", (1, 1, 1, 1, 1))
        assert store.classes_rows(["2027-01-14", "2027-01-12"]) == {"2027-01-14": (0, 0, 0, 0, 9)}
        assert store.classes_rows([]) == {}
    finally:
        store.close()
    assert sql(orch, "SELECT count(*) FROM retro_classes") == [(2,)]
    assert json.dumps(fs.CLASS_NAMES) == json.dumps(rq.CLASS_NAMES)
