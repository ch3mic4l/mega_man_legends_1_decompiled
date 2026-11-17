"""tools/flowreport.py, the zero-token flow report: the eight alerts at their thresholds, the changes-in-a-row count, an inactive lane, the
three finding forms with and without class=, a missing review file, re-alerting, --dry-run, --notify-agent (faked), the exit codes.
Synthetic data only: no Servbot, no git, no real clock (`now` is a constant)."""
import json
import subprocess
import sys
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
import flowreport as fr  # noqa: E402

NOW = 1_800_000_000.0


@pytest.fixture(autouse=True)
def no_real_commands(monkeypatch):
    """No test may start a real servbot, git or herdr: a test that needs a command replaces _run or subprocess.run itself."""
    def refuse(cmd, **kw):
        raise AssertionError(f"a test started a real command: {cmd!r}")
    monkeypatch.setattr(fr.subprocess, "run", refuse)
H = 3600.0
M = 60.0
TH = dict(fr.DEFAULTS)


def task(id, lane="laneA", role="code", state="done", started=None, finished=None, of=None, note=None, report=None, seq=[0]):
    seq[0] += 1
    return {"seq": seq[0], "id": id, "role": role, "state": state, "lane": lane, "started": started, "finished": finished, "of": of,
            "note": note, "report": report, "worktree": "/w/MML1-" + str(lane)}


def review(id, of, verdict, finished, lane_task_lane="laneA", report=None):
    note = {"approve": "VERDICT: APPROVE", "changes": "VERDICT: CHANGES REQUESTED"}[verdict]
    return task(id, lane=None, role="review", finished=finished, of=of, note=note, report=report), of


def data(**kw):
    d = {"tasks": [], "tips": [], "jobs": [], "lanes": {"laneA": "brA"}, "merges": [], "tip_commits": {}, "tip_merge_ts": {},
         "ahead": 0, "last_push": NOW - H, "last_poll": NOW - M, "gates": [], "reviews_text": {}}
    d.update(kw)
    return d


def keys(alerts):
    return sorted(k for k, _, _ in alerts)


def run(d, **th):
    t = dict(TH)
    t.update(th)
    return fr.compute(d, NOW, t)


# ---- the eight alerts: trips at the threshold, not below --------------------------------------------------------------------------

def open_tip(commit_age_h, status="waiting"):
    tip = {"id": "t1", "lane": "laneA", "state": "open", "status": status, "rev": "abcdef123456", "created": 1, "tasks": [], "fixes": [],
           "reviews": [], "job": None}
    return dict(tips=[tip], tip_commits={"t1": [NOW - commit_age_h * H, NOW - H]})


def test_lane_unmerged_hours_threshold():
    assert "lane_unmerged_hours" not in keys(run(data(**open_tip(11.9)))[1])
    assert "lane_unmerged_hours" in keys(run(data(**open_tip(12.1)))[1])
    assert "lane_unmerged_hours" not in keys(run(data(**open_tip(12)))[1])  # equal to the limit: strict >
    # the oldest commit counts, not the newest; a configured threshold moves the line
    assert "lane_unmerged_hours" in keys(run(data(**open_tip(5)), lane_unmerged_hours=4)[1])


def chain(verdicts, lane="laneA"):
    """Tasks and review tasks whose verdicts come in the given order (oldest first)."""
    ts = []
    for i, v in enumerate(verdicts):
        ts.append(task(f"c{i}", lane=lane, finished=NOW - (100 - i) * H))
        r, _ = review(f"c{i}-rev", f"c{i}", v, NOW - (100 - i) * H + 600)
        ts.append(r)
    return ts


def test_changes_in_a_row_threshold_and_ends_at_approval():
    f, a = run(data(tasks=chain(["changes", "changes"])))
    assert f["lanes"]["laneA"]["changes_in_a_row"] == 2 and "lane_changes_in_a_row" not in keys(a)
    f, a = run(data(tasks=chain(["changes", "changes", "changes"])))
    assert f["lanes"]["laneA"]["changes_in_a_row"] == 3 and "lane_changes_in_a_row" in keys(a)
    # an approval ends the run: older changes do not count, newer ones count from the approval
    f, a = run(data(tasks=chain(["changes", "changes", "changes", "approve", "changes"])))
    assert f["lanes"]["laneA"]["changes_in_a_row"] == 1 and "lane_changes_in_a_row" not in keys(a)
    f, a = run(data(tasks=chain(["changes", "changes", "changes", "approve"])))
    assert f["lanes"]["laneA"]["changes_in_a_row"] == 0


def test_lane_idle_threshold():
    def d(idle_min):
        return data(tasks=[task("a", state="done", started=NOW - 3 * H, finished=NOW - idle_min * M)])
    assert "lane_idle_minutes" not in keys(run(d(19))[1])
    assert "lane_idle_minutes" in keys(run(d(21))[1])
    assert "lane_idle_minutes" not in keys(run(d(20))[1])  # equal to the limit: strict >
    # a running task means no idle alert
    d2 = data(tasks=[task("a", state="done", started=NOW - 3 * H, finished=NOW - 90 * M), task("b", state="running", started=NOW - 80 * M)])
    f, a = run(d2)
    assert "lane_idle_minutes" not in keys(a) and f["idle"]["laneA"]["gaps"] == [10 * M]


def test_inactive_lane_is_not_alerted():
    # last coder task started 2 days ago: outside the 24 h window, whatever the gap since
    f, a = run(data(tasks=[task("a", started=NOW - 50 * H, finished=NOW - 49 * H)]))
    assert f["idle"]["laneA"] == {"active": False} and "lane_idle_minutes" not in keys(a)
    assert "inactive" in fr.render_md(f, a, NOW)
    # a lane with no tasks at all
    f, a = run(data())
    assert f["idle"]["laneA"]["active"] is False and not a


def rate_tasks(n_changes, n=10):
    ts = []
    for i in range(n):
        r, _ = review(f"r{i}", "x", "changes" if i < n_changes else "approve", NOW - (n - i) * H)
        ts.append(r)
    return ts


def test_changes_rate_last10_threshold():
    def rate(n_changes, n=10):
        return run(data(tasks=rate_tasks(n_changes, n)))
    f, a = rate(6)
    assert f["reviews"]["last10"]["rate"] == 0.6 and "changes_rate_last10" not in keys(a)  # not above the limit
    f, a = rate(7)
    assert "changes_rate_last10" in keys(a)
    # exactly at a configured limit does not trip, just above does
    assert "changes_rate_last10" not in keys(run(data(tasks=rate_tasks(7)), changes_rate_last10=0.7)[1])
    assert "changes_rate_last10" in keys(run(data(tasks=rate_tasks(7)), changes_rate_last10=0.69)[1])
    # fewer than 10 reviews: no alert (the rate over the last 10 is not defined yet)
    f, a = rate(4, n=4)
    assert "changes_rate_last10" not in keys(a)


def test_unprocessed_event_threshold():
    def d(age_min):
        return data(tasks=[task("a", finished=NOW - age_min * M)], last_poll=NOW - 3 * H)
    f, a = run(d(29))
    assert "unprocessed_event_minutes" not in keys(a) and f["events"]["oldest"]["id"] == "a"
    assert "unprocessed_event_minutes" in keys(run(d(31))[1])
    assert "unprocessed_event_minutes" not in keys(run(d(30))[1])  # equal to the limit: strict >
    # finished before the last poll: processed
    assert not run(data(tasks=[task("a", finished=NOW - 4 * H)], last_poll=NOW - 3 * H))[1]
    # a job counts too, the oldest wins
    f, a = run(data(tasks=[task("a", finished=NOW - 10 * M)], jobs=[{"id": "j1", "finished": NOW - 40 * M}], last_poll=NOW - 3 * H))
    assert f["events"]["oldest"]["id"] == "j1" and f["events"]["count"] == 2
    # no wake-state: the section is empty, never an alert
    assert not run(data(tasks=[task("a", finished=NOW - 90 * M)], last_poll=None))[1]


def test_tip_ready_threshold():
    def d(age_min):
        t = open_tip(1, status="ready")
        t["tips"][0]["job"] = "j1"
        t["tips"][0]["reviews"] = [{"review": "r1"}]
        return data(tasks=[task("r1", role="review", finished=NOW - (age_min + 5) * M)], jobs=[{"id": "j1", "finished": NOW - age_min * M}], **t)
    assert "tip_ready_minutes" not in keys(run(d(29))[1])
    assert "tip_ready_minutes" in keys(run(d(31))[1])
    assert "tip_ready_minutes" not in keys(run(d(30))[1])  # equal to the limit: strict >
    # a tip that is not ready never alerts
    t = open_tip(1, status="held")
    assert "tip_ready_minutes" not in keys(run(data(**t))[1])


def test_origin_behind_threshold():
    assert "origin_behind_hours" not in keys(run(data(ahead=3, last_push=NOW - 7.9 * H))[1])
    assert "origin_behind_hours" in keys(run(data(ahead=3, last_push=NOW - 8.1 * H))[1])
    assert "origin_behind_hours" not in keys(run(data(ahead=3, last_push=NOW - 8 * H))[1])  # equal to the limit: strict >
    # nothing ahead: no alert however old the push
    assert "origin_behind_hours" not in keys(run(data(ahead=0, last_push=NOW - 99 * H))[1])


def gates(results):
    """Gates newest first from a list of 'GREEN'/'FAILED'/'' (a log with no final line yet)."""
    out = []
    for i, r in enumerate(results):
        last = {"GREEN": "GATE60 GREEN abc", "FAILED": "GATE60 FAILED", "": "pc-san: PASS"}[r]
        out.append({"n": 100 - i, "last": last, "mtime": NOW - (i + 1) * H})
    return out


def test_gates_failed_in_a_row_threshold():
    f, a = run(data(gates=gates(["FAILED", "GREEN", "FAILED"])))
    assert f["push_gate"]["gates_failed_in_a_row"] == 1 and "gates_failed_in_a_row" not in keys(a)
    f, a = run(data(gates=gates(["FAILED", "FAILED", "GREEN"])))
    assert f["push_gate"]["gates_failed_in_a_row"] == 2 and "gates_failed_in_a_row" in keys(a)
    # a gate still running is skipped, not a break
    f, a = run(data(gates=gates(["", "FAILED", "FAILED"])))
    assert f["push_gate"]["gates_failed_in_a_row"] == 2
    assert f["push_gate"]["gate"]["result"] == "running"
    # no cap: thirteen failures in a row count as thirteen, and a configured limit above twelve can trip
    f, a = run(data(gates=gates(["FAILED"] * 13 + ["GREEN"])), gates_failed_in_a_row=13)
    assert f["push_gate"]["gates_failed_in_a_row"] == 13 and "gates_failed_in_a_row" in keys(a)
    assert "gates_failed_in_a_row" not in keys(run(data(gates=gates(["FAILED"] * 13 + ["GREEN"])), gates_failed_in_a_row=14)[1])


def test_lane_changes_threshold_is_inclusive():
    # the two count limits trip AT the limit (>=), unlike the duration limits
    assert "lane_changes_in_a_row" in keys(run(data(tasks=chain(["changes", "changes"])), lane_changes_in_a_row=2)[1])
    assert "lane_changes_in_a_row" not in keys(run(data(tasks=chain(["changes"])), lane_changes_in_a_row=2)[1])
    assert "gates_failed_in_a_row" in keys(run(data(gates=gates(["FAILED"])), gates_failed_in_a_row=1)[1])
    assert "gates_failed_in_a_row" not in keys(run(data(gates=gates(["GREEN"])), gates_failed_in_a_row=1)[1])


def test_collect_reads_every_gate_log_back_to_the_first_green(tmp_path, monkeypatch):
    repo = tmp_path / "repo"
    (repo / "config").mkdir(parents=True)
    (repo / "config" / "servbot.yaml").write_text("panes:\n  a: {lane: laneA, branch: brA}\n")
    orch = tmp_path / "orch"
    orch.mkdir()
    for n in range(3, 17):  # gate3..gate16 failed (14 in a row), gate2 green, gate1 failed (older than the green: not read)
        (orch / f"gate{n}.log").write_text("x\nGATE60 FAILED\n")
    (orch / "gate2.log").write_text("GATE60 GREEN abc\n")
    (orch / "gate1.log").write_text("GATE60 FAILED\n")
    monkeypatch.setattr(fr, "_run", lambda cmd, cwd=None: (0, "[]" if "servbot" in cmd[0] else "", ""))
    d = fr.collect({"repo": str(repo), "orch_dir": str(orch), "queue": "q", "window_hours": 24}, NOW, {"branches": {}})
    assert [g["n"] for g in d["gates"]] == list(range(16, 1, -1))
    f, a = fr.compute(d, NOW, dict(TH, gates_failed_in_a_row=13))
    assert f["push_gate"]["gates_failed_in_a_row"] == 14 and "gates_failed_in_a_row" in keys(a)


def test_alert_line_format():
    _, a = run(data(**open_tip(20)))
    line = fr.alert_lines(a)[0]
    assert line.startswith("ALERT lane_unmerged_hours laneA: ") and "20h" in line


# ---- figures ----------------------------------------------------------------------------------------------------------------------

def test_latency_median_and_worst():
    def tip(i, merge_age_min, task_done_age_min):
        return ({"id": f"t{i}", "lane": "laneA", "state": "merged", "tasks": [f"c{i}"], "fixes": []},
                task(f"c{i}", finished=NOW - task_done_age_min * M), NOW - merge_age_min * M)
    rows = [tip(1, 100, 130), tip(2, 50, 140), tip(3, 10, 70)]  # 30, 90, 60 minutes
    d = data(tips=[r[0] for r in rows], tasks=[r[1] for r in rows], tip_merge_ts={r[0]["id"]: r[2] for r in rows})
    f, _ = run(d)
    assert f["latency"]["median"] == 60 * M and f["latency"]["worst"] == 90 * M
    # a merge older than the window is left out
    d["tip_merge_ts"]["t1"] = NOW - 30 * H
    f, _ = run(d)
    assert len(f["latency"]["tips"]) == 2


def test_last_merge_matches_lane_or_branch_name():
    d = data(merges=[{"sha": "x", "ts": NOW - 5 * H, "name": "brA"}, {"sha": "y", "ts": NOW - 9 * H, "name": "laneA"},
                     {"sha": "z", "ts": NOW - 1 * H, "name": "other"}])
    assert run(d)[0]["lanes"]["laneA"]["last_merge"] == NOW - 5 * H


def test_resolve_branches():
    tasks = [task("a", lane="laneB"), task("b", lane="laneC")]
    tasks[0]["worktree"] = "/w/MML1-wtB"
    got = fr.resolve_branches({"laneA": "x", "laneB": None, "laneC": None, "laneD": None}, {"laneC": "cfg"}, tasks, {"/w/MML1-wtB": "gitB"})
    assert got == {"laneA": "x", "laneB": "gitB", "laneC": "cfg", "laneD": None}
    assert fr.resolve_branches({"laneB": None}, {}, tasks, {})["laneB"] == "wtB"  # basename minus the MML1- prefix


# ---- review findings --------------------------------------------------------------------------------------------------------------

def test_finding_forms_parse():
    text = """## Findings

1. **[P2] Bracketed, bold** (`a.c:1`) class=docs
   more words about it
2. [P1] Bracketed, plain
3. **P2 — dash form** class=lint
4. **P3: colon form** (`b.c`) class=process

5. A numbered item that mentions P2 later is not a finding.
Next paragraph mentions class=code but belongs to no item.
6. **[P0] Unknown tag** class=banana

VERDICT: CHANGES REQUESTED
"""
    assert fr.parse_findings(text) == [("P2", "docs"), ("P1", "untagged"), ("P2", "lint"), ("P3", "process"), ("P0", "untagged")]
    assert fr.parse_findings("no findings\n\nVERDICT: APPROVE\n") == []


def test_findings_in_report_and_missing_file():
    t1, _ = review("r1", "x", "changes", NOW - H)
    t2, _ = review("r2", "x", "changes", NOW - 2 * H)
    d = data(tasks=[t1, t2], reviews_text={"r1": "1. **[P2] a** class=code\n2. **P3 — b**\n", "r2": None})
    f, _ = run(d)
    assert f["reviews"]["findings_by_severity"] == {"P0": 0, "P1": 0, "P2": 1, "P3": 1}
    assert f["reviews"]["findings_by_class"]["code"] == 1 and f["reviews"]["findings_by_class"]["untagged"] == 1
    assert f["reviews"]["files_missing"] == 1  # counted, not an error
    assert "missing: 1" in fr.render_md(f, [], NOW)


def test_reviews_per_day_buckets():
    ts = []
    for i, (age_h, v) in enumerate([(2, "approve"), (30, "changes"), (31, "changes"), (60, "approve")]):
        ts.append(review(f"r{i}", "x", v, NOW - age_h * H)[0])
    f, _ = run(data(tasks=ts))
    days = f["reviews"]["days"]
    assert [(x["approve"], x["changes"]) for x in days] == [(1, 0), (0, 2), (1, 0)]
    assert f["reviews"]["window_n"] == 1


def test_parse_verdict():
    assert fr.parse_verdict("VERDICT: APPROVE") == "approve"
    assert fr.parse_verdict("VERDICT: CHANGES REQUESTED") == "changes"
    assert fr.parse_verdict("dispatch: the /new did not give a fresh ready session") is None
    assert fr.parse_verdict(None) is None


def test_report_is_short():
    f, a = run(data(**open_tip(30)))
    assert len(fr.render_md(f, a, NOW).splitlines()) <= 70


# ---- state: new, re-alert, cleared and returned -----------------------------------------------------------------------------------

def test_new_alerts_realert_and_clear():
    a = [("origin_behind_hours", "master", "x")]
    new, st = fr.new_alerts(a, {"alerts": {}}, NOW, 6)
    assert new == a and st["alerts"] == {"origin_behind_hours master": NOW}
    # still in force one hour later: not new, the first report time is kept
    new, st2 = fr.new_alerts(a, st, NOW + H, 6)
    assert new == [] and st2["alerts"] == st["alerts"]
    # exactly realert_hours later: not yet (strict >); just after: reported again
    assert fr.new_alerts(a, st, NOW + 6 * H, 6)[0] == []
    assert fr.new_alerts(a, st, NOW + 6 * H + 1, 6)[0] == a
    new, st3 = fr.new_alerts(a, st2, NOW + 6.1 * H, 6)
    assert new == a and st3["alerts"]["origin_behind_hours master"] == NOW + 6.1 * H
    # cleared (dropped from the state), then back an hour later: new
    new, st4 = fr.new_alerts([], st3, NOW + 7 * H, 6)
    assert new == [] and st4["alerts"] == {}
    new, _ = fr.new_alerts(a, st4, NOW + 8 * H, 6)
    assert new == a


def test_two_alerts_same_key_different_subject_are_separate():
    a = [("lane_unmerged_hours", "l1", "x"), ("lane_unmerged_hours", "l2", "y")]
    _, st = fr.new_alerts(a[:1], {"alerts": {}}, NOW, 6)
    new, _ = fr.new_alerts(a, st, NOW + H, 6)
    assert new == a[1:]


def test_load_state_drops_corrupt_entries(tmp_path):
    p = tmp_path / "s.json"
    good = {"origin_behind_hours master": NOW, "x y": 5}
    bad = {"a b": "broken", "c d": {"x": 1}, "e f": [1], "g h": None, "i j": True, "k l": float("nan"), "m n": float("inf")}
    p.write_text(json.dumps({"alerts": {**good, **bad}}))  # json.dumps writes NaN/Infinity, which json.loads accepts
    assert fr.load_state(p) == {"alerts": good}
    for text in ("", "not json", "[]", "{}", '{"alerts": []}', '{"alerts": "x"}', "null"):
        p.write_text(text)
        assert fr.load_state(p) == {"alerts": {}}
    assert fr.load_state(tmp_path / "missing.json") == {"alerts": {}}


def test_load_state_drops_an_integer_too_big_for_a_float(tmp_path):
    p = tmp_path / "s.json"
    p.write_text('{"alerts": {"a b": 1' + "0" * 400 + ', "c d": -1' + "0" * 400 + ', "e f": 5}}')
    assert fr.load_state(p) == {"alerts": {"e f": 5}}


def test_a_state_file_with_a_huge_integer_does_not_crash_main(env):
    env["state"]["data"] = behind()
    (env["orch"] / "flow-state.json").write_text('{"alerts": {"origin_behind_hours master": 1' + "0" * 400 + "}}")
    assert fr.main(env["argv"]) == 1  # reported as new
    assert json.loads((env["orch"] / "flow-state.json").read_text())["alerts"] == {"origin_behind_hours master": NOW}


def test_a_future_report_stamp_does_not_suppress(tmp_path):
    a = [("origin_behind_hours", "master", "x")]
    assert fr.new_alerts(a, {"alerts": {"origin_behind_hours master": NOW + 99 * H}}, NOW, 6)[0] == a


def test_main_survives_a_corrupt_state_file(env, capsys):
    env["state"]["data"] = behind()
    (env["orch"] / "flow-state.json").write_text('{"alerts": {"origin_behind_hours master": "broken"}}')
    assert fr.main(env["argv"] + ["--dry-run"]) == 1  # reported as new, no traceback
    assert fr.main(env["argv"]) == 1
    assert json.loads((env["orch"] / "flow-state.json").read_text())["alerts"] == {"origin_behind_hours master": NOW}


# ---- main: files, dry run, notify, exit codes -------------------------------------------------------------------------------------

@pytest.fixture
def env(tmp_path, monkeypatch):
    orch = tmp_path / "orch"
    orch.mkdir()
    state = {"data": data(ahead=0)}
    monkeypatch.setattr(fr, "collect", lambda a, now, cfg: state["data"])
    monkeypatch.setattr(fr, "main_checkout", lambda: str(tmp_path))
    calls = []
    monkeypatch.setattr(fr, "_run", lambda cmd, cwd=None: (calls.append(cmd), (0, "", ""))[1])
    cfgp = tmp_path / "flowreport.yaml"
    cfgp.write_text("thresholds:\n  origin_behind_hours: 8\nrealert_hours: 6\n")
    argv = ["--repo", str(tmp_path), "--orch-dir", str(orch), "--config", str(cfgp), "--now", str(NOW)]
    return {"orch": orch, "state": state, "calls": calls, "argv": argv}


def behind():
    return data(ahead=2, last_push=NOW - 9 * H)


def test_exit_0_and_four_files(env, capsys):
    assert fr.main(env["argv"]) == 0
    names = sorted(p.name for p in env["orch"].iterdir())
    assert names == ["flow-report.json", "flow-report.md", "flow-state.json"]  # no alerts: no alerts log
    assert "no alerts" in (env["orch"] / "flow-report.md").read_text().splitlines()[0]
    assert json.loads((env["orch"] / "flow-report.json").read_text())["alerts"] == []


def test_exit_1_new_alert_logs_prints_and_realerts_only_later(env, capsys):
    env["state"]["data"] = behind()
    assert fr.main(env["argv"]) == 1
    out = capsys.readouterr().out
    assert out.startswith("ALERT origin_behind_hours master: ")
    log = (env["orch"] / "flow-alerts.log").read_text()
    assert log.count("ALERT origin_behind_hours master") == 1
    # a second run an hour later: still in force, not new
    assert fr.main(env["argv"][:-1] + [str(NOW + H)]) == 0
    assert capsys.readouterr().out == ""
    assert (env["orch"] / "flow-alerts.log").read_text() == log
    # after realert_hours: reported again
    assert fr.main(env["argv"][:-1] + [str(NOW + 7 * H)]) == 1
    assert (env["orch"] / "flow-alerts.log").read_text().count("ALERT origin_behind_hours") == 2


def test_alert_log_is_appended_atomically_and_keeps_old_lines(env):
    env["state"]["data"] = behind()
    (env["orch"] / "flow-alerts.log").write_text("old line without newline")
    assert fr.main(env["argv"]) == 1
    lines = (env["orch"] / "flow-alerts.log").read_text().splitlines()
    assert lines[0] == "old line without newline" and "ALERT origin_behind_hours master" in lines[1]
    assert not [p for p in env["orch"].iterdir() if p.name.startswith(".")]  # no temp file left


def test_log_write_failure_exits_2_and_the_alert_is_reported_again(env, monkeypatch, capsys):
    env["state"]["data"] = behind()
    real = fr.atomic_write

    def failing(path, text):
        if Path(path).name == "flow-alerts.log":
            raise OSError("disk full")
        return real(path, text)
    monkeypatch.setattr(fr, "atomic_write", failing)
    assert fr.main(env["argv"] + ["--notify-agent", "fable"]) == 2
    cap = capsys.readouterr()
    assert "cannot write" in cap.err and "disk full" in cap.err
    assert not (env["orch"] / "flow-state.json").exists()  # not advanced: nothing counts as reported
    assert env["calls"] == []  # and nobody was told
    # the next run, with the log writable, reports the same alert as new
    monkeypatch.setattr(fr, "atomic_write", real)
    assert fr.main(env["argv"][:-1] + [str(NOW + H)]) == 1
    assert (env["orch"] / "flow-alerts.log").read_text().count("ALERT origin_behind_hours master") == 1


def test_an_unexpected_exception_is_one_internal_error_line_and_exit_2(env, monkeypatch, capsys):
    def boom(*a, **kw):
        raise RuntimeError("two\nlines")
    monkeypatch.setattr(fr, "compute", boom)
    assert fr.main(env["argv"]) == 2
    err = capsys.readouterr().err
    assert err == "flowreport: internal error: RuntimeError: two lines\n" and "Traceback" not in err
    assert list(env["orch"].iterdir()) == []


def test_a_crash_between_the_writes_leaves_no_state_and_no_temp_file(env, monkeypatch, capsys):
    """The state is written last: a crash while writing the log (not an OSError) leaves it unadvanced, so the alert is reported again."""
    env["state"]["data"] = behind()
    real = fr.atomic_write

    def crashing(path, text):
        if Path(path).name == "flow-alerts.log":
            raise RuntimeError("bug")
        return real(path, text)
    monkeypatch.setattr(fr, "atomic_write", crashing)
    assert fr.main(env["argv"] + ["--notify-agent", "fable"]) == 2
    assert capsys.readouterr().err.startswith("flowreport: internal error: RuntimeError: bug")
    assert not (env["orch"] / "flow-state.json").exists() and env["calls"] == []
    assert not [p for p in env["orch"].iterdir() if p.name.startswith(".")]
    monkeypatch.setattr(fr, "atomic_write", real)
    assert fr.main(env["argv"][:-1] + [str(NOW + H)]) == 1  # reported again


def test_keyboard_interrupt_is_not_swallowed(env, monkeypatch):
    def stop(*a, **kw):
        raise KeyboardInterrupt
    monkeypatch.setattr(fr, "compute", stop)
    with pytest.raises(KeyboardInterrupt):
        fr.main(env["argv"])


def test_log_unreadable_exits_2_and_state_stays(env):
    env["state"]["data"] = behind()
    (env["orch"] / "flow-alerts.log").mkdir()  # reading it as a file fails
    assert fr.main(env["argv"]) == 2
    assert not (env["orch"] / "flow-state.json").exists()


def test_dry_run_writes_nothing_and_sends_nothing(env, capsys):
    env["state"]["data"] = behind()
    assert fr.main(env["argv"] + ["--dry-run", "--notify-agent", "fable"]) == 1
    assert list(env["orch"].iterdir()) == []
    assert env["calls"] == []
    assert "# Flow report" in capsys.readouterr().out


def test_notify_called_once_with_new_alerts(env):
    env["state"]["data"] = behind()
    assert fr.main(env["argv"] + ["--notify-agent", "fable"]) == 1
    assert len(env["calls"]) == 1
    cmd = env["calls"][0]
    assert cmd[:4] == ["herdr", "agent", "prompt", "fable"]
    assert "ALERT origin_behind_hours master" in cmd[4] and str(env["orch"] / "flow-report.md") in cmd[4]
    # not again while the alert is not new
    assert fr.main(env["argv"][:-1] + [str(NOW + H), "--notify-agent", "fable"]) == 0
    assert len(env["calls"]) == 1


def test_notify_not_called_without_option_or_without_alerts(env):
    env["state"]["data"] = behind()
    fr.main(env["argv"])
    assert env["calls"] == []
    env["state"]["data"] = data()
    assert fr.main(env["argv"] + ["--notify-agent", "fable"]) == 0
    assert env["calls"] == []


def test_notify_caps_at_six_lines():
    calls = []
    orig = fr._run
    fr._run = lambda cmd, cwd=None: (calls.append(cmd), (0, "", ""))[1]
    try:
        fr.notify("fable", [f"ALERT k s{i}: t" for i in range(9)], "/x/flow-report.md")
    finally:
        fr._run = orig
    text = calls[0][4]
    assert text.count("ALERT k") == 6 and "+3 more" in text


def test_notify_failure_is_only_a_warning(env, monkeypatch, capsys):
    env["state"]["data"] = behind()
    monkeypatch.setattr(fr, "_run", lambda cmd, cwd=None: (1, "", "no such agent"))
    assert fr.main(env["argv"] + ["--notify-agent", "nobody"]) == 1  # exit code unchanged
    assert "warning" in capsys.readouterr().err


def test_exit_2_on_usage_and_collection_error(env, monkeypatch, capsys):
    assert fr.main(["--no-such-option"]) == 2
    good = env["state"]["data"]

    def boom(a, now, cfg):
        raise fr.CollectError("servbot ls failed")
    monkeypatch.setattr(fr, "collect", boom)
    assert fr.main(env["argv"]) == 2
    assert "servbot ls failed" in capsys.readouterr().err
    assert list(env["orch"].iterdir()) == []
    # a broken config is an error of its own: collection works again, so only the config can make this exit 2
    monkeypatch.setattr(fr, "collect", lambda a, now, cfg: good)
    assert fr.main(env["argv"]) == 0
    Path(env["argv"][5]).write_text("thresholds: {bogus_key: 1}\n")
    assert fr.main(env["argv"]) == 2
    assert "unknown threshold bogus_key" in capsys.readouterr().err


BAD_CONFIGS = [
    "thresholds: {lane_idle_minutes: broken}\n", "thresholds: broken\n", "thresholds: [1, 2]\n", "thresholds: {lane_idle_minutes: -1}\n",
    "thresholds: {lane_idle_minutes: .nan}\n", "thresholds: {lane_idle_minutes: .inf}\n", "thresholds: {lane_idle_minutes: true}\n",
    "thresholds: {lane_idle_minutes: null}\n", "thresholds: {lane_idle_minutes: [5]}\n", "realert_hours: soon\n", "realert_hours: -2\n",
    "realert_hours: .nan\n", "realert_hours: null\n", "branches: farmhits\n", "branches: [a, b]\n", "branches: {lane1: 5}\n",
    "branches: {lane1: ''}\n", "thresholds: {lane_idle_minutes: 1" + "0" * 400 + "}\n", "realert_hours: 1" + "0" * 400 + "\n", "branches: {1: x}\n", "nonsense: 1\n", "- a\n- b\n", "just a string\n", "{ unclosed: [\n",
]


@pytest.mark.parametrize("text", BAD_CONFIGS)
def test_malformed_config_is_a_one_line_exit_2(env, text, capsys):
    Path(env["argv"][5]).write_text(text)
    assert fr.main(env["argv"]) == 2
    err = capsys.readouterr().err
    assert err.startswith("flowreport: error: config ") and len(err.strip().splitlines()) == 1
    assert list(env["orch"].iterdir()) == []


def test_empty_and_partial_config_is_fine(tmp_path):
    p = tmp_path / "c.yaml"
    for text, want in (("", (fr.DEFAULTS, 6, {})), ("thresholds:\nrealert_hours: 0\nbranches:\n", (fr.DEFAULTS, 0, {}))):
        p.write_text(text)
        assert fr.load_config(p) == want
    p.write_text("thresholds: {changes_rate_last10: 0.5, lane_idle_minutes: 7}\n")
    assert fr.load_config(p)[0]["changes_rate_last10"] == 0.5


def test_missing_executable_is_exit_2_not_a_traceback(tmp_path, monkeypatch, capsys):
    """The real _run with a program that does not exist: servbot, then git. Every other command is a synthetic success."""
    repo = tmp_path / "repo"
    (repo / "config").mkdir(parents=True)
    (repo / "config" / "servbot.yaml").write_text("panes: {}\n")
    (repo / ".team" / "orch").mkdir(parents=True)

    def fake_run(missing):
        def f(cmd, **kw):
            if cmd[0] == missing:
                raise FileNotFoundError(2, "No such file or directory", cmd[0])
            if cmd[0] == "servbot":
                return subprocess.CompletedProcess(cmd, 0, "[]", "")
            raise AssertionError(f"unexpected command {cmd!r}")
        return f
    for missing in ("servbot", "git"):
        monkeypatch.setattr(fr.subprocess, "run", fake_run(missing))
        monkeypatch.setattr(fr, "main_checkout", lambda: str(repo))
        rc = fr.main(["--repo", str(repo), "--config", str(tmp_path / "none.yaml"), "--now", str(NOW)])
        err = capsys.readouterr().err
        assert rc == 2 and err.startswith(f"flowreport: error: cannot run {missing}") and len(err.strip().splitlines()) == 1
    # no --repo: main_checkout itself needs git (the real main_checkout, so undo the replacement above)
    monkeypatch.undo()
    monkeypatch.setattr(fr.subprocess, "run", fake_run("git"))
    assert fr.main(["--now", str(NOW)]) == 2
    assert "cannot run git" in capsys.readouterr().err


def test_servbot_output_of_the_wrong_shape_is_exit_2(env, monkeypatch, capsys):
    monkeypatch.undo()  # the real collect, with faked commands
    monkeypatch.setattr(fr, "_run", lambda cmd, cwd=None: (0, '{"not": "a list"}', ""))
    assert fr.main(env["argv"][:-2] + ["--now", str(NOW)]) == 2
    assert "not a JSON list" in capsys.readouterr().err


def test_idle_section_leads_with_the_current_state_and_labels_paused_time():
    idle_run = data(tasks=[task("a", started=NOW - 5 * H, finished=NOW - 4 * H), task("b", state="running", started=NOW - 2 * H)])
    idle_gap = data(tasks=[task("a", started=NOW - 5 * H, finished=NOW - 4 * H), task("b", started=NOW - 3 * H, finished=NOW - 2 * H)])
    lines = [l for d in (idle_run, idle_gap) for l in fr.render_md(*run(d)[:1], [], NOW).splitlines() if l.startswith("- laneA")]
    assert lines[0].startswith("- laneA: a task is running; window gaps (include paused time): 1, total 2h00m, worst 2h00m")
    assert lines[1].startswith("- laneA: nothing running for 2h00m (0 queued); window gaps (include paused time): 1, total 1h00m")


def test_help_is_exit_0(capsys):
    assert fr.main(["--help"]) == 0


def test_load_config_defaults_and_override(tmp_path):
    th, realert, br = fr.load_config(tmp_path / "missing.yaml")
    assert th == fr.DEFAULTS and realert == 6 and br == {}
    p = tmp_path / "c.yaml"
    p.write_text("thresholds: {lane_idle_minutes: 5}\nrealert_hours: 2\nbranches: {lane1: farmhits}\n")
    th, realert, br = fr.load_config(p)
    assert th["lane_idle_minutes"] == 5 and th["lane_unmerged_hours"] == 12 and realert == 2 and br == {"lane1": "farmhits"}


def test_shipped_config_matches_defaults():
    th, realert, br = fr.load_config(ROOT / "config" / "flowreport.yaml")
    assert th == fr.DEFAULTS and realert == 6 and br == {"lane1": "farmhits"}


def test_atomic_write_leaves_no_temp(tmp_path):
    fr.atomic_write(tmp_path / "x.md", "hello\n")
    assert [p.name for p in tmp_path.iterdir()] == ["x.md"]
