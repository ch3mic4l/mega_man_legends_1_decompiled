"""tools/flowreport.py, the zero-token flow report: the eight alerts at their thresholds, the changes-in-a-row count, an inactive lane, the
three finding forms with and without class=, a missing review file, re-alerting, --dry-run, --notify-agent (faked), the exit codes.
Synthetic data only: no Servbot, no git, no real clock (`now` is a constant)."""
import json
import sys
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
import flowreport as fr  # noqa: E402

NOW = 1_800_000_000.0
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


def test_changes_rate_last10_threshold():
    def rate(n_changes, n=10):
        ts = []
        for i in range(n):
            r, _ = review(f"r{i}", "x", "changes" if i < n_changes else "approve", NOW - (n - i) * H)
            ts.append(r)
        return run(data(tasks=ts))
    f, a = rate(6)
    assert f["reviews"]["last10"]["rate"] == 0.6 and "changes_rate_last10" not in keys(a)  # not above the limit
    f, a = rate(7)
    assert "changes_rate_last10" in keys(a)
    # fewer than 10 reviews: no alert (the rate over the last 10 is not defined yet)
    f, a = rate(4, n=4)
    assert "changes_rate_last10" not in keys(a)


def test_unprocessed_event_threshold():
    def d(age_min):
        return data(tasks=[task("a", finished=NOW - age_min * M)], last_poll=NOW - 3 * H)
    f, a = run(d(29))
    assert "unprocessed_event_minutes" not in keys(a) and f["events"]["oldest"]["id"] == "a"
    assert "unprocessed_event_minutes" in keys(run(d(31))[1])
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
    # a tip that is not ready never alerts
    t = open_tip(1, status="held")
    assert "tip_ready_minutes" not in keys(run(data(**t))[1])


def test_origin_behind_threshold():
    assert "origin_behind_hours" not in keys(run(data(ahead=3, last_push=NOW - 7.9 * H))[1])
    assert "origin_behind_hours" in keys(run(data(ahead=3, last_push=NOW - 8.1 * H))[1])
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
    # more than realert_hours later: reported again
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

    def boom(a, now, cfg):
        raise fr.CollectError("servbot ls failed")
    monkeypatch.setattr(fr, "collect", boom)
    assert fr.main(env["argv"]) == 2
    assert "servbot ls failed" in capsys.readouterr().err
    assert list(env["orch"].iterdir()) == []
    # a broken config is a collection error too
    Path(env["argv"][5]).write_text("thresholds: {bogus_key: 1}\n")
    assert fr.main(env["argv"]) == 2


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
