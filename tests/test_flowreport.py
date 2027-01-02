"""tools/flowreport.py, the zero-token flow report: alerts at their thresholds, the changes-in-a-row count, an inactive lane, the
three finding forms with and without class=, a missing review file, re-alerting, --dry-run, --notify-agent (faked), the exit codes.
Synthetic data only: no Servbot, no git, no real clock (`now` is a constant)."""
import hashlib
import json
import math
import os
import re
import select
import sqlite3
import subprocess
import sys
import time
from datetime import datetime
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
import flowreport as fr  # noqa: E402
import flowstore as fs  # noqa: E402

NOW = 1_800_000_000.0
_REAL_SUBPROCESS_RUN = subprocess.run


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


def agent_rec(c, status="idle", ready=True, **kw):
    """The `agent_states()` record of a Herdr agent that Servbot would dispatch to as coder pane `c` (change one field to make it not)."""
    cwd = (c.get("worktrees") or ["/home/u/MML1-x"])[0]
    r = {"agent": c.get("kind") or "claude", "terminal": "term_" + c["pane"], "title": c["pane"], "cwd": cwd, "status": status, "ready": ready}
    r.update(kw)
    return r


def data(**kw):
    d = {"tasks": [], "tips": [], "jobs": [], "lanes": {"laneA": "brA"}, "merges": [], "tip_commits": {}, "tip_merge_ts": {},
         "ahead": 0, "last_push": NOW - H, "last_poll": NOW - M, "gates": [], "reviews_text": {}}
    if kw.get("coders") is not None and "agent_states" not in kw:  # Herdr read, every coder's agent dispatchable (m7-flowalert1fix)
        d["agent_states"] = {c["pane"]: agent_rec(c) for c in kw["coders"]}
    d.update(kw)
    return d


def keys(alerts):
    return sorted(k for k, _, _ in alerts)


def run(d, **th):
    t = dict(TH)
    t.update(th)
    return fr.compute(d, NOW, t)


NEW_COVERAGE = ("coder_starved_minutes", "coder_type_queue_below", "review_ready")  # alerts apart from the coder_idle tests below


@pytest.mark.parametrize("minutes, threshold, count", [(31, 30, 1), (29, 30, 0), (30, 30, 0), (120, 0, 0)])
def test_review_ready_threshold_and_disabled(minutes, threshold, count):
    r = dict(task("review", lane=None, role="review", state="queued"), model="opus", created=NOW - minutes * M)
    _, alerts = run(data(tasks=[r], reviewers=[{"pane": "r1", "model": "opus"}, {"pane": "r2", "model": "codex"}]),
                    review_ready_minutes=threshold)
    waiting = [a for a in alerts if a[0] == "review_ready"]
    assert waiting == ([("review_ready", "review", "ready 31 min, 1 review pane(s) of its model enabled")] if count else [])


@pytest.mark.parametrize("state, finished, count", [("running", None, 0), ("done", NOW - 10 * M, 0), ("done", NOW - 40 * M, 1)])
def test_review_ready_waits_for_latest_dependency(state, finished, count):
    old = task("old", finished=NOW - 2 * H)
    dep = task("dep", state=state, finished=finished)
    r = dict(task("review", role="review", state="queued"), model="opus", created=NOW - 3 * H, deps=["old", "dep"])
    _, alerts = run(data(tasks=[old, dep, r]))
    waiting = [a for a in alerts if a[0] == "review_ready"]
    assert len(waiting) == count
    if count:
        assert waiting == [("review_ready", "review", "ready 40 min, 0 review pane(s) of its model enabled")]


@pytest.mark.parametrize("runnable, count", [(None, 0), ({}, 0), ({"review": NOW - 10 * M}, 0), ({"review": NOW - H}, 1)])
def test_review_ready_uses_dispatch_blockers_and_transition_clock(runnable, count):
    r = dict(task("review", role="review", state="ready"), model="opus", created=NOW - 3 * H)
    _, alerts = run(data(tasks=[r], runnable=runnable))
    assert len([a for a in alerts if a[0] == "review_ready"]) == count


def test_review_ready_uses_normal_episode_and_realert_rules():
    r = dict(task("review", role="review", state="queued"), model="opus", created=NOW - H)
    _, alerts = run(data(tasks=[r]))
    a = [a for a in alerts if a[0] == "review_ready"]
    key = ("review_ready", "review")
    assert fr.new_alerts(a, {}, NOW, 6) == (a, {key: "new"})
    assert fr.new_alerts(a, {key: NOW}, NOW + H, 6) == ([], {key: "hold"})
    assert fr.new_alerts(a, {key: NOW}, NOW + 6 * H + 1, 6) == (a, {key: "repeat"})
    assert fr.new_alerts([], {key: NOW}, NOW + H, 6) == ([], {})
    assert fr.new_alerts(a, {}, NOW + H, 6) == (a, {key: "new"})


def test_review_ready_collects_enabled_matching_review_panes(tmp_path):
    (tmp_path / "config").mkdir()
    (tmp_path / "config" / "servbot.yaml").write_text(
        "models:\n  opus: {agent: claude}\n  reviewer: {model: opus, effort: medium, labels: {pool: review}}\n"
        "panes:\n"
        "  r1: {model: reviewer, sections: [Reviewer rules]}\n"
        "  r2: {model: reviewer, sections: [Reviewer rules], enabled: false}\n"
        "  r3: {model: codex, sections: [Reviewer rules]}\n"
        "  coder: {model: reviewer, sections: [Coder rules]}\n")
    panes = fr._servbot_coders(tmp_path, role="review")
    assert [p["pane"] for p in panes] == ["r1", "r3"]
    r = dict(task("review", lane=None, role="review", state="queued"), model="reviewer", created=NOW - H)
    _, alerts = run(data(tasks=[r], reviewers=panes))
    assert ("review_ready", "review", "ready 60 min, 1 review pane(s) of its model enabled") in alerts
    r["effort"] = "high"
    _, alerts = run(data(tasks=[r], reviewers=panes))
    assert ("review_ready", "review", "ready 60 min, 0 review pane(s) of its model enabled") in alerts


def run_idle(d, **th):
    """compute() without the other coverage alerts: the coder_idle tests pin that alert alone (the others have their own tests)."""
    f, a = run(d, **th)
    return f, [x for x in a if x[0] not in NEW_COVERAGE]


def running_pane():
    running = dict(task("stuck", state="running", started=NOW - 2 * H), pane="coder", pane_id="w1:p2")
    pane = {"name": "coder", "pane_id": "w1:p2", "terminal_id": "term_1", "state_change_seq": 45, "agent_status": "idle"}
    return running, pane


@pytest.mark.parametrize("minutes,alerts", [(29, False), (30, False), (31, True)])
def test_running_pane_idle_threshold(minutes, alerts):
    running, pane = running_pane()
    d = data(tasks=[running], idle_panes=[pane])
    first, a = fr.compute(d, NOW - minutes * M, TH)
    assert a == []
    pane["agent_status"] = "done"
    _, a = fr.compute(d, NOW, TH, previous_panes=first["task_panes"])
    assert a == ([("task_pane_idle_minutes", "stuck", "pane coder (done) idle for 31.0m (limit 30m)")] if alerts else [])


@pytest.mark.parametrize("visible,alerts,listed", [
    ("■ You’ve hit your usage limit. Try again at Dec 9th.\n\n› Ask Codex\n", False, True),
    ("✻ Crunched for 1m 7s · 1 shell still running\n❯\n", False, False),
    ("❯\n", True, False)])
def test_a_limited_or_shell_waiting_pane_is_no_idle_alert(visible, alerts, listed):
    running, pane = running_pane()
    plain = data(tasks=[running], idle_panes=[pane])
    first, _ = fr.compute(plain, NOW - H, TH)
    f, a = fr.compute(data(tasks=[running], idle_panes=[dict(pane, visible=visible)]), NOW, TH, previous_panes=first["task_panes"])
    assert [k for k, *_ in a] == (["task_pane_idle_minutes"] if alerts else [])
    md = fr.render_md(f, a, NOW)
    assert ("Usage-limited panes" in md) == listed == ("stuck on coder: You’ve hit your usage limit. Try again at Dec 9th." in md)


def test_read_visible_reads_only_running_tasks_panes_and_survives_a_failure(monkeypatch):
    running, pane = running_pane()
    other = dict(pane, name="other", pane_id="w1:p9")
    calls = []

    def fake(cmd, **kw):
        calls.append((cmd, kw))
        return 0, "text", ""
    monkeypatch.setattr(fr, "_run", fake)
    assert fr.read_visible([pane, other], [running]) == [dict(pane, visible="text"), other]
    assert calls == [(["herdr", "agent", "read", "coder", "--source", "visible"], {"timeout": 5})]

    def broken(cmd, **kw):
        raise fr.CollectError("timeout")
    monkeypatch.setattr(fr, "_run", broken)
    assert fr.read_visible([pane], [running]) == [dict(pane, visible="")]
    assert fr.read_visible(None, [running]) is None


@pytest.mark.parametrize("changed", ["open job", "pane", "sequence", "terminal", "session", "attempt", "unavailable", "working"])
def test_running_pane_idle_alert_requires_same_idle_pane_and_no_open_job(changed):
    running, pane = running_pane()
    d = data(tasks=[running], idle_panes=[pane])
    first, _ = fr.compute(d, NOW - H, TH)
    if changed == "open job":
        d["jobs"] = [{"id": "j1", "task": "stuck", "state": "open"}]
    elif changed in ("unavailable", "working"):
        d["idle_panes"] = None if changed == "unavailable" else []
    elif changed == "attempt":
        running["started"] = NOW - 40 * M
    else:
        field, value = {"pane": ("pane_id", "w1:p9"), "sequence": ("state_change_seq", 46),
                        "terminal": ("terminal_id", "term_2"), "session": ("agent_session", {"value": "new"})}[changed]
        pane[field] = value
    f, a = fr.compute(d, NOW, TH, previous_panes=first["task_panes"])
    assert a == []
    if changed == "unavailable":
        assert "Herdr unavailable" in fr.render_md(f, a, NOW)


@pytest.mark.parametrize("failure", ["missing", "timeout", "nonzero", "malformed"])
def test_herdr_unavailable_skips_collection(failure, monkeypatch):
    def fake(cmd, **kw):
        assert cmd == ["herdr", "agent", "list"] and kw["timeout"] == 5
        if failure == "missing":
            raise FileNotFoundError("herdr")
        if failure == "timeout":
            raise subprocess.TimeoutExpired(cmd, 5)
        return subprocess.CompletedProcess(cmd, 1 if failure == "nonzero" else 0, "", "")
    monkeypatch.setattr(fr.subprocess, "run", fake)
    assert fr.idle_panes() is None


def test_herdr_collects_only_idle_or_done_agents(monkeypatch):
    _, pane = running_pane()
    agents = [pane, dict(pane, pane_id="w1:p3", agent_status="done"), dict(pane, agent_status="working"),
              dict(pane, state_change_seq=None)]
    monkeypatch.setattr(fr, "_run", lambda cmd, **kw: (0, json.dumps({"result": {"agents": agents}}), ""))
    assert fr.idle_panes() == agents[:2]


@pytest.mark.parametrize("minutes", [19, 20, 21])
def test_review_changes_unhandled_threshold(minutes):
    r, _ = review("r", "code", "changes", NOW - minutes * M)
    overdue = fr.unhandled_reviews([r], [], NOW, TH["review_changes_unhandled"], TH["review_changes_max_age_hours"])
    _, alerts = run(data(tasks=[r], unhandled_reviews=overdue))
    assert alerts == ([("review_changes_unhandled", "r", "review of code asked for changes 21.0m ago and has no follow-up "
                       "(limit 20m). Put the review file name in the fix brief. Do not use --after r because Servbot blocks the fix.")]
                      if minutes > 20 else [])


def test_review_changes_alert_link(tmp_path):
    r, _ = review("mml-m7-flowquiet20a-r1-review", "mml-m7-flowquiet20a-r1", "changes", NOW - H,
                  report="/repo/.team/m7-flowquiet20a-r1-review.md")
    r["started"] = NOW - 2 * H
    _, alerts = run(data(tasks=[r], unhandled_reviews=[r]))
    message, = [text for key, subject, text in alerts if key == "review_changes_unhandled" and subject == r["id"]]
    link = re.search(r"Put (\S+) in the fix brief\.", message)
    assert link and link[1] == "m7-flowquiet20a-r1-review.md", message
    # An unrelated ID cannot clear the review by naming convention.
    brief = tmp_path / "repair-task.md"
    fix = dict(task("mml-m7-repair-r1", state="queued"), created=NOW - M, brief=str(brief), deps=[])
    brief.write_text("Fix the findings.")
    assert fr.unhandled_reviews([r, fix], [], NOW, 20, 24) == [r]
    brief.write_text(f"Fix the findings in {link[1]}.")
    assert fr.unhandled_reviews([r, fix], [], NOW, 20, 24) == []
    assert r["id"] not in fix["deps"]
    fix["deps"] = [r["id"]]
    assert fr.unhandled_reviews([fix, r], [], NOW, 20, 24) == [r]


@pytest.mark.parametrize("state,blocked", [("queued", True), ("ready", True), ("running", False),
                                           ("parked", False), ("done", False)])
@pytest.mark.parametrize("ident", ["codefix1-r1", "code-r2"])
def test_review_changes_blocked_fix(state, blocked, ident):
    r, _ = review("r", "code-r1", "changes", NOW - H)
    r["started"] = NOW - 2 * H
    fix = dict(task(ident, state=state), created=NOW - M, deps=["other", "r"])
    overdue = fr.unhandled_reviews([fix, r], [], NOW, 20, 24)
    _, alerts = run(data(tasks=[fix, r], unhandled_reviews=overdue))
    assert [a[1] for a in alerts if a[0] == "review_changes_unhandled"] == (["r"] if blocked else [])


@pytest.mark.parametrize("hours,max_age_hours,alerts", [(24, 24, True), (25, 24, False), (25, 26, True)])
def test_review_changes_max_age(hours, max_age_hours, alerts):
    r, _ = review("r", "code", "changes", NOW - hours * H)
    overdue = fr.unhandled_reviews([r], [], NOW, TH["review_changes_unhandled"], max_age_hours)
    assert overdue == ([r] if alerts else [])


@pytest.mark.parametrize("link,handled", [
    ("review dep", False), ("target dep", True), ("earlier target dep", False), ("brief", True), ("brief path", True),
    ("similar file", False), ("failed fix", False), ("done fix", True), ("later approval", True),
])
def test_review_changes_handling(link, handled, tmp_path):
    r, _ = review("r", "code", "changes", NOW - H, report="/repo/.team/code-review.md")
    r["started"] = NOW - H - 10 * M
    brief = tmp_path / "fix-task.md"
    brief.write_text("Read `/repo/.team/code-review.md.extra`." if link == "similar file" else "Fix the review.")
    followup = dict(task("fix", state="queued"), created=NOW - M, brief=str(brief))
    tasks = [r, followup]
    if link in ("review dep", "target dep", "earlier target dep", "failed fix", "done fix"):
        followup["deps"] = ["code"] if "target dep" in link else ["r"]
        if link == "earlier target dep":
            followup["created"] = NOW - 2 * H
        if link in ("failed fix", "done fix"):
            followup["state"] = link.split()[0]
    elif link == "brief":
        brief.write_text("Read `/repo/.team/code-review.md`.")
    elif link == "brief path":
        followup["brief"] = str(tmp_path / "code-review.md")
    elif link == "later approval":
        tasks.append(review("approval", "code", "approve", NOW - M)[0])
    assert fr.unhandled_reviews(tasks, [], NOW, TH["review_changes_unhandled"],
                                TH["review_changes_max_age_hours"]) == ([] if handled else [r])


@pytest.mark.parametrize("field", ["tasks", "fixes"])
@pytest.mark.parametrize("state,hours,handled", [("open", 0.5, True), ("merged", 0.5, True),
                                                ("superseded", 0.5, False), ("open", 2, False)])
def test_review_changes_tip_links(field, state, hours, handled):
    r, _ = review("r", "code", "changes", NOW - H)
    tip = {"state": state, "created": NOW - hours * H, field: ["code"]}
    handled = handled or (field == "fixes" and state in ("open", "merged"))   # m7-orchtool2: `--fixes` links whenever recorded
    assert fr.unhandled_reviews([r], [tip], NOW, TH["review_changes_unhandled"],
                                TH["review_changes_max_age_hours"]) == ([] if handled else [r])


@pytest.mark.parametrize("state,handled", [("merged", True), ("open", True), ("superseded", False)])
def test_review_changes_a_fixes_tip_recorded_before_the_verdict(state, handled):
    """m7-orchtool2: tip t230 (`--fixes mml-m7-stgpair2-r1 mml-m7-stgpair2fix-r1`) was recorded 8 min before the stgpair2fix
    review asked for changes, so the alert repeated after the tip merged. A tip whose fixes name the reviewed task is its follow-up."""
    r, _ = review("mml-m7-stgpair2fix-r1-review", "mml-m7-stgpair2fix-r1", "changes", NOW - 2 * H)
    tip = {"id": "t230", "state": state, "created": NOW - 2 * H - 8 * M, "tasks": [],
           "fixes": ["mml-m7-stgpair2-r1", "mml-m7-stgpair2fix-r1"]}
    assert fr.unhandled_reviews([r], [tip], NOW, TH["review_changes_unhandled"],
                                TH["review_changes_max_age_hours"]) == ([] if handled else [r])
    _, alerts = run(data(tasks=[r], tips=[tip], unhandled_reviews=fr.unhandled_reviews(
        [r], [tip], NOW, TH["review_changes_unhandled"], TH["review_changes_max_age_hours"])))
    assert [a for a in alerts if a[0] == "review_changes_unhandled"] == ([] if handled else [
        ("review_changes_unhandled", r["id"], "review of mml-m7-stgpair2fix-r1 asked for changes 120.0m ago and has no "
         "follow-up (limit 20m). Put the review file name in the fix brief. Do not use --after mml-m7-stgpair2fix-r1-review "
         "because Servbot blocks the fix.")])


@pytest.mark.parametrize("id,state,handled", [
    ("code-r10", "cancelled", True), ("code-r10", "failed", True), ("code-r10", "queued", True),
    ("code-r8", "done", False), ("codefix-r10", "done", False), ("code-r10-review", "done", False),
])
def test_review_changes_later_attempt(id, state, handled):
    r, target = review("r", "code-r9", "changes", NOW - H)
    tasks = [task(target), r, task(id, state=state)]
    assert fr.unhandled_reviews(tasks, [], NOW, TH["review_changes_unhandled"],
                                TH["review_changes_max_age_hours"]) == ([] if handled else [r])


def test_review_changes_followup_queued_before_review_closed_real_case(tmp_path):
    """m7-flowfollow1 (12-22 12:45): mml-m7-sinkmerge20afix1-r1 was queued 1.0 min before mml-m7-sinkmerge20a-r1-review closed
    (7.3 min after it started). Both the brief reference and the `<stem>fixN` id must handle it when created after review start."""
    rev_started = 1797969846.7210672
    rev_finished = 1797970344.248557
    fix_created = 1797970283.0894575
    check_now = rev_finished + 25 * M
    r, _ = review("mml-m7-sinkmerge20a-r1-review", "mml-m7-sinkmerge20a-r1", "changes", rev_finished,
                  report="/home/chris/MML1/.team/m7-sinkmerge20a-r1-review.md")
    r["started"] = rev_started
    brief = tmp_path / "m7-sinkmerge20afix1-r1-task.md"
    brief.write_text("Fix the findings in /home/chris/MML1/.team/m7-sinkmerge20a-r1-review.md.\n")
    # 1. Exact real case (fixN id + brief naming review report, running, created between started and finished).
    fix_real = dict(task("mml-m7-sinkmerge20afix1-r1", state="running"), created=fix_created, brief=str(brief))
    assert fr.unhandled_reviews([r, fix_real], [], check_now, TH["review_changes_unhandled"],
                                TH["review_changes_max_age_hours"]) == []
    # 2. Brief reference alone (unrelated task id, still created between started and finished).
    fix_by_brief = dict(task("mml-m7-other-r1", state="running"), created=fix_created, brief=str(brief))
    assert fr.unhandled_reviews([r, fix_by_brief], [], check_now, TH["review_changes_unhandled"],
                                TH["review_changes_max_age_hours"]) == []
    # 3. `<stem>fixN` id alone (no brief, still created between started and finished).
    fix_by_id = dict(task("mml-m7-sinkmerge20afix1-r1", state="running"), created=fix_created, brief=None)
    assert fr.unhandled_reviews([r, fix_by_id], [], check_now, TH["review_changes_unhandled"],
                                TH["review_changes_max_age_hours"]) == []


@pytest.mark.parametrize("state,handled", [
    ("queued", True), ("ready", True), ("running", True), ("parked", True), ("done", True),
    ("cancelled", False), ("failed", False), ("unknown", False), (None, False), ("", False),
])
def test_review_changes_followup_states(state, handled, tmp_path):
    """Contract (f): only closed FOLLOWUP_STATES handle a review; cancelled, failed and unknown states stay an alert."""
    r, _ = review("mml-m7-x20a-r1-review", "mml-m7-x20a-r1", "changes", NOW - H,
                  report="/repo/.team/m7-x20a-r1-review.md")
    r["started"] = NOW - H - 10 * M
    brief = tmp_path / "m7-x20afix1-r1-task.md"
    brief.write_text("Fix /repo/.team/m7-x20a-r1-review.md.\n")
    fix = dict(task("mml-m7-x20afix1-r1", state=state), created=NOW - H - 2 * M, brief=str(brief))
    assert fr.unhandled_reviews([r, fix], [], NOW, TH["review_changes_unhandled"],
                                TH["review_changes_max_age_hours"]) == ([] if handled else [r])


@pytest.mark.parametrize("created_offset_s,handled", [
    (-60, False), (0, False), (1, True),
])
def test_review_changes_followup_created_vs_review_started(created_offset_s, handled, tmp_path):
    """A follow-up must be created strictly after the review started (both by brief reference and by `<stem>fixN` id)."""
    r, _ = review("mml-m7-x20a-r1-review", "mml-m7-x20a-r1", "changes", NOW - H,
                  report="/repo/.team/m7-x20a-r1-review.md")
    r["started"] = NOW - H - 10 * M
    created = r["started"] + created_offset_s
    brief = tmp_path / "fix.md"
    brief.write_text("Read /repo/.team/m7-x20a-r1-review.md.\n")
    by_brief = dict(task("mml-m7-other-r1", state="queued"), created=created, brief=str(brief))
    by_id = dict(task("mml-m7-x20afix1-r1", state="queued"), created=created, brief=None)
    for cand in (by_brief, by_id):
        assert fr.unhandled_reviews([r, cand], [], NOW, TH["review_changes_unhandled"],
                                    TH["review_changes_max_age_hours"]) == ([] if handled else [r])


def test_review_changes_brief_naming_only_coder_report_stays_alert(tmp_path):
    """A brief that names only the coder's report (not the review's report) must stay an alert."""
    r, _ = review("mml-m7-x20a-r1-review", "mml-m7-x20a-r1", "changes", NOW - H,
                  report="/repo/.team/m7-x20a-r1-review.md")
    r["started"] = NOW - H - 10 * M
    brief = tmp_path / "other-task.md"
    brief.write_text("Read /repo/.team/m7-x20a-r1-report.md for background.\n")
    other = dict(task("mml-m7-other-r1", state="running"), created=NOW - H - 2 * M, brief=str(brief))
    assert fr.unhandled_reviews([r, other], [], NOW, TH["review_changes_unhandled"],
                                TH["review_changes_max_age_hours"]) == [r]


@pytest.mark.parametrize("target_id,cand_id,handled", [
    # Accepted `<stem>fixN` forms (with or without `-rM`).
    ("mml-m7-x20a-r1", "mml-m7-x20afix1-r1", True),
    ("mml-m7-x20a-r1", "mml-m7-x20afix12-r2", True),
    ("mml-m7-x20a-r1", "mml-m7-x20afix1", True),
    ("mml-m7-x20a", "mml-m7-x20afix1-r1", True),
    # Similar stems and refused foreign forms: must stay an alert.
    ("mml-m7-x20a-r1", "mml-m7-x20abfix1-r1", False),
    ("mml-m7-x20ab-r1", "mml-m7-x20afix1-r1", False),
    ("mml-m7-x20afix1-r1", "mml-m7-x20afix1-r1", False),
    ("mml-m7-x20afix1-r1", "mml-m7-x20a-r1", False),
    ("mml-m7-x20a-r1", "mml-m7-x20afix-r1", False),
    ("mml-m7-x20a-r1", "mml-m7-x20afix0-r1", False),
    ("mml-m7-x20a-r1", "mml-m7-x20afix01-r1", False),
    ("mml-m7-x20a-r1", "mml-m7-x20afix1a-r1", False),
    ("mml-m7-x20a-r1", "mml-m7-x20a-fix1-r1", False),
    ("mml-m7-x20a-r1", "mml-m7-x20afix1-r1-review", False),
])
def test_review_changes_fix_id_matching_and_similar_stems(target_id, cand_id, handled):
    """Contract (a)/(e): `<stem>fixN` matches only the target's exact stem plus fixN (N >= 1), never similar stems."""
    r, _ = review(target_id + "-review", target_id, "changes", NOW - H,
                  report=f"/repo/.team/{target_id}-review.md")
    r["started"] = NOW - H - 10 * M
    cand = dict(task(cand_id, state="running"), created=NOW - H - 2 * M, brief=None)
    assert fr.unhandled_reviews([r, cand], [], NOW, TH["review_changes_unhandled"],
                                TH["review_changes_max_age_hours"]) == ([] if handled else [r])


def test_review_changes_followup_identity_and_fail_closed(tmp_path, monkeypatch):
    """Contract (a)/(b)/(f): changing role, missing/unreadable brief, missing/invalid/out-of-order timestamps fail closed."""
    r, _ = review("mml-m7-x20a-r1-review", "mml-m7-x20a-r1", "changes", NOW - H,
                  report="/repo/.team/m7-x20a-r1-review.md")
    r["started"] = NOW - H - 10 * M
    # Non-code role never counts as follow-up.
    non_code = dict(task("mml-m7-x20afix1-r1", role="review", state="done"), created=NOW - H - 2 * M)
    assert fr.unhandled_reviews([r, non_code], [], NOW, TH["review_changes_unhandled"],
                                TH["review_changes_max_age_hours"]) == [r]
    # Missing or invalid `created` fails closed.
    for bad_created in (None, "bad", True, float("nan")):
        cand = dict(task("mml-m7-x20afix1-r1", state="running"), created=bad_created)
        assert fr.unhandled_reviews([r, cand], [], NOW, TH["review_changes_unhandled"],
                                    TH["review_changes_max_age_hours"]) == [r]
    # Missing, invalid, or out-of-order `started` (> finished) is unknown start (`None`) and fails closed even when `created > finished`.
    for bad_started in (None, "bad", True, float("nan"), float("inf"), NOW - H + 60):
        r_bad = dict(r, started=bad_started)
        assert fr._review_start(r_bad) is None
        cand = dict(task("mml-m7-x20afix1-r1", state="running"), created=NOW - H + 30)
        assert fr.unhandled_reviews([r_bad, cand], [], NOW, TH["review_changes_unhandled"],
                                    TH["review_changes_max_age_hours"]) == [r_bad]
    # Missing brief file fails closed.
    missing = dict(task("mml-m7-other-r1", state="running"), created=NOW - H - 2 * M,
                   brief=str(tmp_path / "does-not-exist.md"))
    assert fr.unhandled_reviews([r, missing], [], NOW, TH["review_changes_unhandled"],
                                TH["review_changes_max_age_hours"]) == [r]
    # Unreadable brief file (OSError) fails closed.
    brief = tmp_path / "unreadable.md"
    brief.write_text("Read /repo/.team/m7-x20a-r1-review.md.\n")
    monkeypatch.setattr(fr, "_read_text", lambda p: (_ for _ in ()).throw(OSError("denied")))
    unreadable = dict(task("mml-m7-other-r1", state="running"), created=NOW - H - 2 * M, brief=str(brief))
    assert fr.unhandled_reviews([r, unreadable], [], NOW, TH["review_changes_unhandled"],
                                TH["review_changes_max_age_hours"]) == [r]
    # Missing review report fails closed for brief-only match.
    r_norep = dict(r, report=None)
    assert fr.unhandled_reviews([r_norep, unreadable], [], NOW, TH["review_changes_unhandled"],
                                TH["review_changes_max_age_hours"]) == [r_norep]


@pytest.mark.parametrize("mode", ["id-only", "brief-only"])
def test_review_changes_out_of_order_start_finished_lt_created_lt_started(mode, tmp_path):
    """m7-flowfollow1fix1: out-of-order `started > finished` with `finished < created < started` (and `created > started`)
    must stay an alert for both ID-only and brief-only matching."""
    r, _ = review("mml-m7-x20a-r1-review", "mml-m7-x20a-r1", "changes", NOW - 3600,
                  report="/repo/.team/m7-x20a-r1-review.md")
    r["started"] = NOW - 1800
    assert fr._review_start(r) is None
    brief = tmp_path / "fix.md"
    brief.write_text("Fix /repo/.team/m7-x20a-r1-review.md.\n")
    for created in (NOW - 2700, NOW - 900):  # finished < created < started, and created > started
        if mode == "id-only":
            cand = dict(task("mml-m7-x20afix1-r1", state="running"), created=created, brief=None)
        else:
            cand = dict(task("mml-m7-other-r1", state="running"), created=created, brief=str(brief))
        assert fr.unhandled_reviews([r, cand], [], NOW, TH["review_changes_unhandled"],
                                    TH["review_changes_max_age_hours"]) == [r]


@pytest.mark.parametrize("mode", ["id-only", "brief-only"])
@pytest.mark.parametrize("bad_started", [None, "bad", True, float("nan"), float("inf")])
def test_review_changes_missing_or_invalid_start_with_created_after_finished(mode, bad_started, tmp_path):
    """m7-flowfollow1fix1: missing or invalid `started` is unknown start and never clears on ID-only or brief-only time matching,
    even when `created > finished` and even alongside another review that has a valid start."""
    r_bad, _ = review("mml-m7-x20a-r1-review", "mml-m7-x20a-r1", "changes", NOW - 3600,
                      report="/repo/.team/m7-x20a-r1-review.md")
    r_bad["started"] = bad_started
    r_good, _ = review("mml-m7-y20a-r1-review", "mml-m7-y20a-r1", "changes", NOW - 3600,
                       report="/repo/.team/m7-y20a-r1-review.md")
    r_good["started"] = NOW - 4200
    brief = tmp_path / "fix.md"
    brief.write_text("Fix /repo/.team/m7-x20a-r1-review.md and /repo/.team/m7-y20a-r1-review.md.\n")
    created = NOW - 1800  # created > finished
    if mode == "id-only":
        cand_bad = dict(task("mml-m7-x20afix1-r1", state="running"), created=created, brief=None)
        cand_good = dict(task("mml-m7-y20afix1-r1", state="running"), created=created, brief=None)
    else:
        cand_bad = dict(task("mml-m7-other1-r1", state="running"), created=created, brief=str(brief))
        cand_good = dict(task("mml-m7-other2-r1", state="running"), created=created, brief=str(brief))
    assert fr.unhandled_reviews([r_bad, cand_bad], [], NOW, TH["review_changes_unhandled"],
                                TH["review_changes_max_age_hours"]) == [r_bad]
    # Even when another overdue review gives a non-None oldest_start, r_bad must stay an alert while r_good clears.
    assert fr.unhandled_reviews([r_bad, r_good, cand_bad, cand_good], [], NOW, TH["review_changes_unhandled"],
                                TH["review_changes_max_age_hours"]) == [r_bad]


@pytest.mark.parametrize("bad_started", [None, "bad", NOW - 1800])
@pytest.mark.parametrize("link", ["review dep", "target dep", "tip fixes"])
def test_review_changes_explicit_links_still_clear_unknown_start(bad_started, link):
    """m7-flowfollow1fix1: explicit links (`--after` review/target, tip `--fixes`) still clear a review with an unknown start."""
    r, _ = review("mml-m7-x20a-r1-review", "mml-m7-x20a-r1", "changes", NOW - 3600,
                  report="/repo/.team/m7-x20a-r1-review.md")
    r["started"] = bad_started
    tasks, tips = [r], []
    if link == "review dep":
        tasks.append(dict(task("mml-m7-other-r1", state="running"), created=NOW - 4000, deps=[r["id"]]))
    elif link == "target dep":
        tasks.append(dict(task("mml-m7-other-r1", state="queued"), created=NOW - 1800, deps=["mml-m7-x20a-r1"]))
    else:
        tips.append({"state": "open", "created": NOW - 4000, "tasks": [], "fixes": ["mml-m7-x20a-r1"]})
    assert fr.unhandled_reviews(tasks, tips, NOW, TH["review_changes_unhandled"],
                                TH["review_changes_max_age_hours"]) == []


# ---- threshold alerts -----------------------------------------------------------------------------------------------------------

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


def test_a_lane_gap_alone_is_no_alert():
    """One shared queue (user 2026-11-26): a lane without a task is a figure, never an alert; the idle alert follows coders."""
    def d(idle_min):
        return data(tasks=[task("a", state="done", started=NOW - 3 * H, finished=NOW - idle_min * M)])
    for minutes in (19, 21, 600):
        f, a = run(d(minutes))
        assert not a and f["idle"]["laneA"]["current_gap"] == minutes * M
    d2 = data(tasks=[task("a", state="done", started=NOW - 3 * H, finished=NOW - 90 * M), task("b", state="running", started=NOW - 80 * M)])
    f, a = run(d2)
    assert not a and f["idle"]["laneA"]["gaps"] == [10 * M]
    assert f["idle"]["laneA"]["running"] and f["idle"]["laneA"]["current_gap"] is None


def test_parked_lane_is_busy_and_excluded_from_queued_count():
    d = data(tasks=[task("a", started=NOW - 3 * H, finished=NOW - H),
                    task("b", state="parked", started=NOW - 40 * M),
                    task("c", state="queued"), task("d", state="ready")])
    f, a = run(d)
    assert not a
    assert f["idle"]["laneA"]["current_gap"] is None
    assert f["idle"]["laneA"]["queued"] == 2
    assert f["summary"]["lanes_idle_now"] == 0
    assert "- laneA: a task is parked on its jobs" in fr.render_md(f, a, NOW)


def test_parked_alert_uses_park_time_and_lists_open_jobs():
    d = data(tasks=[task("a", state="parked", started=NOW - 26 * H)],
             jobs=[{"id": "j1", "task": "a", "state": "open", "created": NOW - 3 * H},
                   {"id": "j2", "task": "a", "state": "done", "created": NOW - 3 * H, "finished": NOW - H},
                   {"id": "j3", "task": "a", "state": "open", "created": NOW - 2 * H}],
             parked_at={"a": NOW - 2 * H})
    assert not run(d)[1]  # Equal to the default limit, even though the first job is older.
    f, a = run(d, lane_parked_minutes=119)
    assert a == [("lane_parked_minutes", "a", "laneA: parked on jobs j1, j3 for 2h00m (limit 119m)")]
    assert f["idle"]["laneA"]["active"] and f["idle"]["laneA"]["current_gap"] is None
    d["parked_at"]["a"] -= M
    assert keys(run(d)[1]) == ["lane_parked_minutes"]
    d["parked_at"].clear()
    assert run(d)[1] == [("lane_parked_minutes", "a", "laneA: parked on jobs j1, j3 for about 3h00m (limit 120m)")]


def test_park_times_reads_current_attempt_for_the_queue(tmp_path):
    path = tmp_path / "events.log"
    path.write_text(
        "2026-11-17T20:50:00-08:00 task-park queue=mml id=a jobs=j1 lane=laneA\n"
        "2026-11-17T20:51:00-08:00 task-park queue=mml id=a jobs=j2 lane=laneA\n"
        "2026-11-17T20:52:00-08:00 task-park queue=other id=a jobs=j3 lane=laneA\n"
        "2026-11-17T20:51:00-08:00 task-park queue=mml id=b jobs=j4 lane=laneA\n"
        "2026-11-17T20:50:00-08:00 task-park queue=mml id=c jobs=j5 lane=laneA\n"
    )
    started = 1794977459.5  # 20:50:59.5 PST
    tasks = [task("a", state="parked", started=started), task("b", state="running", started=started),
             task("c", state="parked", started=started)]
    assert fr.park_times(path, "mml", tasks) == {"a": started + 0.5}
    assert fr.park_times(tmp_path / "missing", "mml", tasks) == {}


def test_queued_only_lane_still_alerts_after_last_task():
    d = data(tasks=[task("a", started=NOW - 3 * H, finished=NOW - H), task("b", state="queued")])
    f, a = run(d)
    assert f["idle"]["laneA"]["queued"] == 1
    assert f["idle"]["laneA"]["current_gap"] == H
    assert not a  # a lane gap is no alert any more; no coder pane is configured here


def test_inactive_lane_is_not_alerted():
    # last coder task started 2 days ago: outside the 24 h window, whatever the gap since
    f, a = run(data(tasks=[task("a", started=NOW - 50 * H, finished=NOW - 49 * H)]))
    assert f["idle"]["laneA"] == {"active": False} and not a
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
    monkeypatch.setattr(fr, "_run", lambda cmd, cwd=None, **kw: (0, "[]" if "servbot" in cmd[0] else "", ""))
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


# m7-retrotool35 (retro 2026-12-19, Rework 12-12 #1): `latency.median` read -1304 s because the merge time was the merge commit's
# committer time (when automerge MADE the candidate, before the coder's last finish), not when the tip landed (Servbot's `closed`).

def _collect_latency(tmp_path, monkeypatch, tips, tasks, commit_ts, queue="q"):
    """collect() on fake Servbot lists and a fake git whose `log -1 --format=%ct SHA` gives COMMIT_TS[SHA]; returns (data, git calls)."""
    repo = tmp_path / "repo"
    (repo / "config").mkdir(parents=True)
    (repo / "config" / "servbot.yaml").write_text("panes:\n  a: {lane: laneA, branch: brA}\n")
    orch = tmp_path / "orch"
    orch.mkdir()
    calls = []

    def fake(cmd, cwd=None, **kw):
        if cmd[0] == "servbot":
            return 0, json.dumps(tips if cmd[1] == "tip" else tasks if cmd[1] == "ls" else []), ""
        if cmd[0] == "git" and cmd[3:6] == ["log", "-1", "--format=%ct"]:    # git -C REPO log -1 --format=%ct SHA
            calls.append(cmd[-1])
            v = commit_ts.get(cmd[-1])
            if v is None:
                return 128, "", "bad object"
            return 0, (v if isinstance(v, str) else f"{v:.0f}\n"), ""   # a str is printed as is (empty or unparsed output)
        return 0, "", ""
    monkeypatch.setattr(fr, "_run", fake)
    return fr.collect({"repo": str(repo), "orch_dir": str(orch), "queue": queue, "window_hours": 24}, NOW, {"branches": {}}), calls


def test_latency_reads_the_landing_time_when_the_merge_commit_precedes_the_last_finish(tmp_path, monkeypatch):
    """The fixture of 2026-12-19 (t1227): merge commit made 1304 s before the task's finish, the tip closed 4564 s after it. The
    latency is +4564 s from `closed`; the commit time is never read for a tip that has one (control: the old reading gave -1304)."""
    fin = NOW - 2 * H
    tips = [{"id": "t1227", "lane": "laneA", "state": "merged", "tasks": ["c1"], "fixes": [], "merged_as": "f82ab11632", "closed": fin + 4564}]
    d, calls = _collect_latency(tmp_path, monkeypatch, tips, [task("c1", finished=fin)], {"f82ab11632": fin - 1304})
    assert d["tip_merge_ts"] == {"t1227": fin + 4564} and calls == []
    f, _ = run(d)
    assert f["latency"]["median"] == 4564 and f["latency"]["worst"] == 4564 and f["latency"]["merged_before_finish"] == []
    old = dict(d, tip_merge_ts={"t1227": fin - 1304})
    assert run(old)[0]["latency"]["median"] is None          # the old reading: left out now, never a negative median


@pytest.mark.parametrize("closed,commit,want", [
    (NOW - H, NOW - 3 * H, NOW - H),          # closed wins over the commit time
    (None, NOW - 3 * H, NOW - 3 * H),         # no closed: the commit time is the fallback
    ("12:00", NOW - 3 * H, NOW - 3 * H),      # a closed that is not a number is no time
    (True, NOW - 3 * H, NOW - 3 * H),         # nor is a bool
    (None, None, None),                       # neither: unknown, the tip is left out (never 0)
])
def test_merge_time_of_states(closed, commit, want):
    assert fr.merge_time_of({"closed": closed}, commit) == want


# m7-retrotool35fix1 (review of m7-retrotool35 r1, P2): a merged tip whose merge time cannot be read was dropped from the latency
# without a word, and the median of the other tips looked complete. Each failed lookup is now a named GAP with its reason.

@pytest.mark.parametrize("tip,commit_ts,calls_want,reason", [
    ({"merged_as": "deadbeef00", "closed": None}, {}, ["deadbeef00"],
     "no `closed` time; `git log -1 --format=%ct deadbeef00` exited 128"),                       # git exits non-zero
    ({"closed": None}, {}, [], "no `closed` time and no `merged_as` commit"),                      # no commit to look up
    ({"merged_as": "deadbeef00", "closed": "12:00"}, {"deadbeef00": ""}, ["deadbeef00"],
     "`closed` '12:00' is not a number; `git log -1 --format=%ct deadbeef00` printed no time"),  # empty successful output
    ({"merged_as": "deadbeef00"}, {"deadbeef00": "yesterday\n"}, ["deadbeef00"],
     "no `closed` time; `git log -1 --format=%ct deadbeef00` printed unparsed 'yesterday' (not a decimal integer)"),  # no number
])
def test_failed_merge_time_lookup_alone_is_a_named_gap(tmp_path, monkeypatch, tip, commit_ts, calls_want, reason):
    """The failed lookup alone: no latency sample, no median, and the tip is a GAP (figures and Markdown) with its reason, never a 0."""
    tips = [{"id": "t1", "lane": "laneA", "state": "merged", "tasks": ["c1"], "fixes": [], **tip}]
    d, calls = _collect_latency(tmp_path, monkeypatch, tips, [task("c1", finished=NOW - H)], commit_ts)
    assert calls == calls_want and d["tip_merge_ts"] == {"t1": None} and d["tip_merge_unknown"] == {"t1": reason}
    f, _ = run(d)
    la = f["latency"]
    assert la["tips"] == [] and la["median"] is None and la["complete"] is False and la["unknown_n"] == 1
    assert la["unknown"] == [{"tip": "t1", "lane": "laneA", "reason": reason}]
    md = fr.render_md(f, [], NOW)
    assert f"- GAP: merge time of tip t1 (laneA) unknown, left out of the median: {reason}" in md
    assert "(INCOMPLETE: 1 merged tip(s) without a merge time left out)" in md


# m7-retrotool35fix2 (review of m7-retrotool35fix1 r1, P2): `%ct` was read with float(), which took fractions, exponents, nan and
# infinities as times. Contract row (e): git's `%ct` is one decimal integer; every other form is a named GAP.

CT_REFUSED = [
    ("1.5", "unparsed '1.5' (not a decimal integer)"),                 # a fraction
    ("1e9", "unparsed '1e9' (not a decimal integer)"),                 # exponent notation
    ("nan", "unparsed 'nan' (not a decimal integer)"),                 # not a number
    ("inf", "unparsed 'inf' (not a decimal integer)"),                 # an infinity
    ("-inf", "unparsed '-inf' (not a decimal integer)"),
    ("Infinity", "unparsed 'Infinity' (not a decimal integer)"),
    ("-5", "unparsed '-5' (not a decimal integer)"),                   # a sign
    ("+5", "unparsed '+5' (not a decimal integer)"),
    ("1_000", "unparsed '1_000' (not a decimal integer)"),             # int() takes `_` separators
    ("\u0661\u0662", "unparsed '\u0661\u0662' (not a decimal integer)"),  # Arabic-Indic digits: int() and `\d` take them
    ("0x10", "unparsed '0x10' (not a decimal integer)"),               # hex
    ("1 2", "unparsed '1 2' (not a decimal integer)"),                 # two numbers
    ("", "no time"),                                                   # empty
    ("9" * 400, f"out-of-range {('9' * 400)[:40]!r} (not an integer of at most 12 digits)"),    # overflow: float() of it is inf or an error
    ("9" * 13, f"out-of-range {'9' * 13!r} (not an integer of at most 12 digits)"),              # one digit over the bound
    ("0" + "9" * 12, f"out-of-range '0{'9' * 12}' (not an integer of at most 12 digits)"),       # leading zeros count toward the bound
    # m7-retrotool35fix3: past Python's int-string limit (4300 digits) int() raised ValueError and crashed collect()
    ("9" * 5000, f"out-of-range {('9' * 5000)[:40]!r} (not an integer of at most 12 digits)"),
]


@pytest.mark.parametrize("text,reason", CT_REFUSED)
def test_parse_ct_refuses_every_form_but_a_decimal_integer(text, reason):
    assert fr.parse_ct(text) == (None, reason)


@pytest.mark.parametrize("text,want", [("1766140000", 1766140000), ("0", 0), ("001766140000", 1766140000), ("9" * 12, 10 ** 12 - 1)])
def test_parse_ct_accepts_a_decimal_integer(text, want):
    assert fr.parse_ct(text) == (want, None)


@pytest.mark.parametrize("exc", [ValueError, OverflowError])
def test_parse_ct_conversion_error_is_the_out_of_range_reason(monkeypatch, exc):
    """m7-retrotool35fix3: an int() failure inside the bound (forced here: the length check keeps it from happening) is the same
    named reason, never an exception out of collect()."""
    def boom(_text):
        raise exc("forced")
    monkeypatch.setattr(fr, "int", boom, raising=False)
    assert fr.parse_ct("1766140000") == (None, "out-of-range '1766140000' (not an integer of at most 12 digits)")


@pytest.mark.parametrize("printed,why", [("1.5\n", "unparsed '1.5' (not a decimal integer)"),
                                         ("1e9\n", "unparsed '1e9' (not a decimal integer)"),
                                         ("nan\n", "unparsed 'nan' (not a decimal integer)"),
                                         ("inf\n", "unparsed 'inf' (not a decimal integer)"),
                                         ("-5\n", "unparsed '-5' (not a decimal integer)"),
                                         ("", "no time"),
                                         ("9" * 400 + "\n", f"out-of-range {('9' * 400)[:40]!r} (not an integer of at most 12 digits)"),
                                         ("9" * 5000 + "\n", f"out-of-range {('9' * 5000)[:40]!r} (not an integer of at most 12 digits)")])
def test_merge_commit_time_outside_the_integer_grammar_is_a_named_gap(tmp_path, monkeypatch, printed, why):
    """`git log -1 --format=%ct` printing a fraction, an exponent, nan, inf, a sign, nothing or an overflowing integer: no sample, the
    tip is a GAP with its reason, unknown_n 1, complete false, and the median text says INCOMPLETE (float() took the first four)."""
    reason = f"no `closed` time; `git log -1 --format=%ct deadbeef00` printed {why}"
    tips = [{"id": "t1", "lane": "laneA", "state": "merged", "tasks": ["c1"], "fixes": [], "merged_as": "deadbeef00"}]
    d, calls = _collect_latency(tmp_path, monkeypatch, tips, [task("c1", finished=NOW - H)], {"deadbeef00": printed})
    assert calls == ["deadbeef00"] and d["tip_merge_ts"] == {"t1": None} and d["tip_merge_unknown"] == {"t1": reason}
    f, _ = run(d)
    la = f["latency"]
    assert la["tips"] == [] and la["median"] is None and la["unknown_n"] == 1 and la["complete"] is False
    assert fr.flatten_metrics(f)["latency.unknown_n"] == 1
    md = fr.render_md(f, [], NOW)
    assert f"- GAP: merge time of tip t1 (laneA) unknown, left out of the median: {reason}" in md
    assert "(INCOMPLETE: 1 merged tip(s) without a merge time left out)" in md


def test_merge_commit_time_plain_integer_is_accepted(tmp_path, monkeypatch):
    """Control: a plain decimal integer (with git's newline) is a sample; no GAP, complete."""
    tips = [{"id": "t1", "lane": "laneA", "state": "merged", "tasks": ["c1"], "fixes": [], "merged_as": "deadbeef00"}]
    d, calls = _collect_latency(tmp_path, monkeypatch, tips, [task("c1", finished=NOW - H)], {"deadbeef00": f"{int(NOW - 30 * M)}\n"})
    assert calls == ["deadbeef00"] and d["tip_merge_ts"] == {"t1": float(int(NOW - 30 * M))} and d["tip_merge_unknown"] == {}
    la = run(d)[0]["latency"]
    assert la["median"] == 30 * M and la["unknown_n"] == 0 and la["complete"] is True
    assert "GAP:" not in fr.render_md(run(d)[0], [], NOW)


def test_failed_merge_time_lookup_beside_a_valid_sample_marks_the_median_incomplete(tmp_path, monkeypatch):
    """A failed lookup (git exit 128) beside a tip with a real `closed`: the median reads only the valid sample, and the report says
    it is incomplete and names the tip it lacks (control: the valid tip alone is complete, with no GAP line)."""
    tips = [{"id": "t1", "lane": "laneA", "state": "merged", "tasks": ["c1"], "fixes": [], "closed": NOW - 30 * M},
            {"id": "t2", "lane": "laneA", "state": "merged", "tasks": ["c2"], "fixes": [], "merged_as": "deadbeef00", "closed": None}]
    tasks = [task("c1", finished=NOW - H), task("c2", finished=NOW - H)]
    d, calls = _collect_latency(tmp_path, monkeypatch, tips, tasks, {})
    assert calls == ["deadbeef00"]
    f, _ = run(d)
    la = f["latency"]
    assert la["median"] == 30 * M and [x["tip"] for x in la["tips"]] == ["t1"]
    assert la["complete"] is False and [x["tip"] for x in la["unknown"]] == ["t2"]
    md = fr.render_md(f, [], NOW)
    assert "median 30m, worst 30m (INCOMPLETE: 1 merged tip(s) without a merge time left out)" in md
    assert "- GAP: merge time of tip t2 (laneA) unknown" in md and "exited 128" in md
    assert fr.flatten_metrics(f)["latency.unknown_n"] == 1
    ok, _ = _collect_latency(tmp_path / "control", monkeypatch, tips[:1], tasks[:1], {})   # own folder: collect() made repo/ above
    f2, _ = run(ok)
    assert f2["latency"]["complete"] is True and f2["latency"]["unknown"] == []
    md2 = fr.render_md(f2, [], NOW)
    assert "GAP:" not in md2 and "INCOMPLETE" not in md2


def test_merged_tip_missing_from_the_merge_time_map_is_a_gap():
    """Data whose collect recorded no entry for a merged tip (no time, no reason) is a GAP too, never a silent skip."""
    d = data(tips=[{"id": "t9", "lane": "laneA", "state": "merged", "tasks": [], "fixes": []}], tasks=[])
    la = run(d)[0]["latency"]
    assert la["unknown"] == [{"tip": "t9", "lane": "laneA", "reason": "no merge time recorded"}] and la["complete"] is False


def test_trend_marks_an_incomplete_median():
    """The trend row of the median carries `(incomplete)` on a day whose last run left merged tips out; other rows and days do not."""
    day1 = NOW - fr.DAY
    runs = [(day1, {"latency.median": 600.0, "latency.unknown_n": 0.0})]
    L = fr.build_trend(runs, {"latency.median": 1200.0, "latency.unknown_n": 1.0}, NOW)
    row = next(x for x in L if "`latency.median`" in x)
    assert row.count("(incomplete)") == 1 and row.rstrip(" |").endswith("20m (incomplete)")
    assert all("(incomplete)" not in x for x in L if "`latency.median`" not in x)


def test_a_merge_recorded_before_the_last_finish_is_listed_apart_never_in_the_median(tmp_path):
    """Two tips: one real latency (+30 min), one merge time before the last finish (fix round finished later). The median and
    worst read only the real one; the other is listed under merged_before_finish and in the Markdown."""
    tips = [{"id": "t1", "lane": "laneA", "state": "merged", "tasks": ["c1"], "fixes": []},
            {"id": "t2", "lane": "laneA", "state": "merged", "tasks": ["c2"], "fixes": ["c3"]}]
    tasks = [task("c1", finished=NOW - 90 * M), task("c2", finished=NOW - 3 * H), task("c3", finished=NOW - 40 * M)]
    d = data(tips=tips, tasks=tasks, tip_merge_ts={"t1": NOW - 60 * M, "t2": NOW - 2 * H})
    f, _ = run(d)
    la = f["latency"]
    assert la["median"] == 30 * M and la["worst"] == 30 * M and [x["tip"] for x in la["tips"]] == ["t1"]
    assert la["merged_before_finish"] == [{"tip": "t2", "lane": "laneA", "seconds": -80 * M}]
    md = fr.render_md(f, [], NOW)
    assert "1 tip(s) recorded as merged BEFORE their last coder task finished" in md and "t2 laneA 4800 s early" in md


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


def test_legacy_bullet_findings_parse():
    """m7-retrolint3: the bullet forms `- [P2]`, `- **P2 —`, `- P2:` count; a bullet that starts with no priority does not, and
    ends the finding before it (its class= tag is not the finding's)."""
    text = """- [P2] `tools/x.py:1`: bracketed bullet
- **P2 — Bold dash bullet.** `a.sh:87`: words class=code
* P3: star colon bullet
- Verification bullet that mentions P2 and class=lint later
- P1 plain bullet class=rule
-P2 no space is no bullet
- **P2 fixed:** a re-review's status line class=code
- **P2, closed.** another
- **P1-1:** closed. another
1. **P3 fixed — numbered status line**
- P2 resolved: plain
- **P2 — Fixed-point coordinates overflow** (stageasm6 r1: a finding, no status line)
"""
    assert fr.parse_findings(text) == [("P2", "untagged"), ("P2", "code"), ("P3", "untagged"), ("P1", "rule"),
                                     ("P2", "untagged")]


# The two reviews the flow report missed on 2026-11-17 (retro proposal 3), their finding lines as written (shortened).
RETRY28B_R1 = """# m7-retry28b r1 review

Reviewed `/home/chris/MML1-swfix` range `e0c58e586..0a107e05f` against the retry28b task and current function rulings.

- [P2] `tools/functriage.py:243`: `matching_sibling` accepts the families export's `MAIN` state as evidence of MATCHING C whenever the member is absent from the FUNCTIONAL census.

No blocking finding in the game-C promotion: the dispatcher passes the real `u16` member.

Review checks: extentlint 0 hits; xdeclcheck no findings; devicelint 0 findings.
"""
LOOPFIX1_R1 = """# m7-loopfix1 r1 review

Reviewed `d2a8979b3..656799ef2` from the immutable git objects in `/home/chris/MML1-decomp`.

- **P2 — Validate the farm retry's shard results before accepting PASS.** `tools/orch/gate_pytest.sh:87`: the new retry path accepts exit 0 plus a `gate-pytest-farm: PASS` line without checking the returned file lists.

Verification: extentlint reported 0 hits, xdeclcheck printed no conflicts, devicelint reported 0 findings.

VERDICT: CHANGES REQUESTED
REVIEW: DONE
"""


@pytest.mark.parametrize("text", [RETRY28B_R1, LOOPFIX1_R1], ids=["retry28b-r1", "loopfix1-r1"])
def test_the_two_missed_bullet_reviews_count_one_finding_each(text):
    assert fr.parse_findings(text) == [("P2", "untagged")]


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


# ---- alert planning: new, re-alert, cleared and returned --------------------------------------------------------------------------

def test_new_alerts_realert_and_clear():
    a = [("origin_behind_hours", "master", "x")]
    key = ("origin_behind_hours", "master")
    new, kinds = fr.new_alerts(a, {}, NOW, 6)
    assert new == a and kinds == {key: "new"}
    # still in force one hour later: not new
    new, kinds = fr.new_alerts(a, {key: NOW}, NOW + H, 6)
    assert new == [] and kinds == {key: "hold"}
    # exactly realert_hours later: not yet (strict >); just after: reported again
    assert fr.new_alerts(a, {key: NOW}, NOW + 6 * H, 6)[0] == []
    new, kinds = fr.new_alerts(a, {key: NOW}, NOW + 6 * H + 1, 6)
    assert new == a and kinds == {key: "repeat"}
    # cleared (nothing in force), then back: new again
    assert fr.new_alerts([], {key: NOW}, NOW + 7 * H, 6) == ([], {})
    assert fr.new_alerts(a, {}, NOW + 8 * H, 6)[0] == a


def test_two_alerts_same_key_different_subject_are_separate():
    a = [("lane_unmerged_hours", "l1", "x"), ("lane_unmerged_hours", "l2", "y")]
    new, _ = fr.new_alerts(a, {("lane_unmerged_hours", "l1"): NOW}, NOW + H, 6)
    assert new == a[1:]


def test_a_future_report_stamp_does_not_suppress():
    a = [("origin_behind_hours", "master", "x")]
    assert fr.new_alerts(a, {("origin_behind_hours", "master"): NOW + 99 * H}, NOW, 6)[0] == a


def test_the_same_alert_twice_in_one_run_is_one_episode():
    monkey_alerts = [("origin_behind_hours", "master", "x"), ("origin_behind_hours", "master", "y")]
    new, kinds = fr.new_alerts(monkey_alerts, {}, NOW, 6)
    assert len(new) == 1 and kinds == {("origin_behind_hours", "master"): "new"}


# ---- the old files: read for the one-time import, never an error -------------------------------------------------------------------

def test_read_old_files_drops_corrupt_entries(tmp_path):
    good = {"origin_behind_hours master": NOW, "x y": 5}
    bad = {"a b": "broken", "c d": {"x": 1}, "e f": [1], "g h": None, "i j": True, "k l": float("nan"), "m n": float("inf"), "o\u0000p q": 1}
    (tmp_path / "flow-state.json").write_text(json.dumps({"alerts": {**good, **bad}}))  # json.dumps writes NaN/Infinity, which json.loads accepts
    assert fr.read_old_files(tmp_path)["alerts"] == good
    for text in ("", "not json", "[]", "{}", '{"alerts": []}', '{"alerts": "x"}', "null", '{"alerts": {"a b": 1}}\x00'):
        (tmp_path / "flow-state.json").write_text(text)
        assert fr.read_old_files(tmp_path)["alerts"] in ({}, {"a b": 1}) or text.endswith("\x00")
    assert fr.read_old_files(tmp_path / "missing") == {"alerts": {}, "events": [], "skipped": 0, "skipped_alerts": 0}


def test_read_old_files_drops_an_integer_too_big_for_a_float(tmp_path):
    (tmp_path / "flow-state.json").write_text('{"alerts": {"a b": 1' + "0" * 400 + ', "c d": -1' + "0" * 400 + ', "e f": 5}}')
    assert fr.read_old_files(tmp_path)["alerts"] == {"e f": 5}


def test_read_old_files_directories_and_binary_are_empty(tmp_path):
    (tmp_path / "flow-state.json").mkdir()
    (tmp_path / "flow-alerts.log").write_bytes(b"\xff\xfe\x00junk\n2026-11-17 08:00:00 ALERT a b: ok\n")
    old = fr.read_old_files(tmp_path)
    assert old["alerts"] == {} and len(old["events"]) == 1 and old["skipped"] == 1


def test_flatten_metrics_keys_use_names_never_positions():
    f, _ = run(data(**open_tip(30)))
    f["latency"]["tips"] = [{"tip": "tip.7", "lane": "laneA", "seconds": 90.0}]
    f["tips_ready"] = [{"id": "t9", "lane": "laneA", "since": 5.0}]
    m = fr.flatten_metrics(f)
    assert m["latency.tips.tip_7.seconds"] == 90.0 and m["tips_ready.t9.since"] == 5.0
    assert m["lanes.laneA.tip.unmerged"] == 2 and "now" not in m and "summary.unmerged_total" in m
    assert "reviews.days.0.approve" in m  # the days list has no names: by position, 0 = newest
    assert not [k for k in m if k.startswith("lanes.0") or ".tips.0" in k or "tips_ready.0" in k]
    assert all(isinstance(v, float) for v in m.values())
    # a bool, a string and a non-finite number are not metrics
    assert fr.flatten_metrics({"a": True, "b": "x", "c": float("nan"), "d": 1 + 10 ** 400, "e": [None, 2]}) == {"e.1": 2.0}


def test_summary_counts_unmerged_and_idle_lanes():
    d = data(tasks=[task("a", started=NOW - 5 * H, finished=NOW - 4 * H)], **open_tip(30))
    f, _ = run(d)
    assert f["summary"] == {"unmerged_total": 2, "lanes_active": 1, "lanes_idle_now": 1}


# ---- main: files, dry run, notify, exit codes -------------------------------------------------------------------------------------

@pytest.fixture
def env(tmp_path, monkeypatch):
    orch = tmp_path / "orch"
    orch.mkdir()
    state = {"data": data(ahead=0)}
    monkeypatch.setattr(fr, "collect", lambda a, now, cfg: state["data"])
    monkeypatch.setattr(fr, "main_checkout", lambda: str(tmp_path))
    calls = []
    monkeypatch.setattr(fr, "_run", lambda cmd, cwd=None, **kw: (calls.append(cmd), (0, "", ""))[1])
    cfgp = tmp_path / "flowreport.yaml"
    cfgp.write_text("thresholds:\n  origin_behind_hours: 8\nrealert_hours: 6\n")
    argv = ["--repo", str(tmp_path), "--orch-dir", str(orch), "--config", str(cfgp), "--now", str(NOW)]
    return {"orch": orch, "state": state, "calls": calls, "argv": argv}


def behind():
    return data(ahead=2, last_push=NOW - 9 * H)


def rows(env, sql, *params):
    con = sqlite3.connect(str(env["orch"] / "flow.db"))
    try:
        return con.execute(sql, params).fetchall()
    finally:
        con.close()


def at(env, t):
    return env["argv"][:-1] + [str(t)]


def tree(env):
    return sorted(p.name for p in env["orch"].iterdir())


def test_pane_idle_time_is_carried_across_runs_but_resets_when_herdr_is_unavailable(env, capsys):
    running, pane = running_pane()
    d = data(tasks=[running], idle_panes=[pane])
    env["state"]["data"] = d
    assert fr.main(at(env, NOW - 31 * M)) == 0
    assert fr.main(at(env, NOW)) == 1
    assert "ALERT task_pane_idle_minutes stuck: pane coder (idle) idle for 31.0m" in capsys.readouterr().out
    d["idle_panes"] = None
    assert fr.main(at(env, NOW + M)) == 0
    assert "Herdr unavailable" in (env["orch"] / "flow-report.md").read_text()
    d["idle_panes"] = [pane]
    assert fr.main(at(env, NOW + H)) == 0


def test_exit_0_report_and_database_only(env, capsys):
    assert fr.main(env["argv"]) == 0
    assert tree(env) == ["flow-report.md", "flow.db"]  # no flow-report.json, flow-alerts.log, flow-state.json, no journal left
    assert "no alerts" in (env["orch"] / "flow-report.md").read_text().splitlines()[0]
    assert rows(env, "PRAGMA user_version") == [(2,)]
    assert rows(env, "SELECT count(*) FROM runs") == [(1,)] and rows(env, "SELECT count(*) FROM metrics")[0][0] > 20
    assert rows(env, "SELECT count(*) FROM alert_episodes") == [(0,)] and rows(env, "SELECT count(*) FROM alert_events") == [(0,)]
    assert (env["orch"] / "flow.db").stat().st_mode & 0o777 == 0o600
    assert json.loads(rows(env, "SELECT figures FROM runs")[0][0])["window_hours"] == 24


def test_exit_1_new_alert_prints_records_an_episode_and_realerts_only_later(env, capsys):
    env["state"]["data"] = behind()
    assert fr.main(env["argv"]) == 1
    out = capsys.readouterr().out
    assert out.startswith("ALERT origin_behind_hours master: ")
    assert rows(env, "SELECT key, subject, first_seen, last_reported, cleared FROM alert_episodes") == [
        ("origin_behind_hours", "master", NOW, NOW, None)]
    assert rows(env, "SELECT kind FROM alert_events") == [("new",)]
    # a second run an hour later: still in force, not new, the last-reported time stays
    assert fr.main(at(env, NOW + H)) == 0
    assert capsys.readouterr().out == ""
    assert rows(env, "SELECT last_reported FROM alert_episodes") == [(NOW,)] and rows(env, "SELECT count(*) FROM alert_events") == [(1,)]
    # after realert_hours: reported again, same episode
    assert fr.main(at(env, NOW + 7 * H)) == 1
    assert rows(env, "SELECT kind FROM alert_events ORDER BY id") == [("new",), ("repeat",)]
    assert rows(env, "SELECT count(*), max(last_reported) FROM alert_episodes") == [(1, NOW + 7 * H)]
    # it stops holding: the episode is cleared and an event says so; back later: a new episode
    env["state"]["data"] = data(ahead=0)
    assert fr.main(at(env, NOW + 8 * H)) == 0
    assert rows(env, "SELECT cleared FROM alert_episodes") == [(NOW + 8 * H,)]
    assert rows(env, "SELECT kind FROM alert_events ORDER BY id")[-1] == ("cleared",)
    env["state"]["data"] = behind()
    assert fr.main(at(env, NOW + 9 * H)) == 1
    assert rows(env, "SELECT count(*) FROM alert_episodes") == [(2,)] and rows(env, "SELECT count(*) FROM alert_episodes WHERE cleared IS NULL") == [(1,)]


def test_metrics_are_stored_under_stable_keys_and_indexed(env):
    env["state"]["data"] = data(**open_tip(30))
    assert fr.main(env["argv"]) == 1  # the unmerged-hours alert
    keys_ = {r[0] for r in rows(env, "SELECT key FROM metrics")}
    assert {"lanes.laneA.tip.unmerged", "push_gate.hours_since_push", "summary.lanes_idle_now", "reviews.last10.rate"} - keys_ == {"reviews.last10.rate"}  # no review: rate None
    assert rows(env, "SELECT value FROM metrics WHERE key = 'lanes.laneA.tip.unmerged'") == [(2.0,)]
    idx = {r[0] for r in rows(env, "SELECT name FROM sqlite_master WHERE type = 'index'")}
    assert "metrics_key_time" in idx
    assert [r[2] for r in rows(env, "PRAGMA index_info(metrics_key_time)")] == ["key", "time"]


def test_atomic_report_is_written_and_no_temp_file_is_left(env):
    env["state"]["data"] = behind()
    fr.main(env["argv"])
    assert not [p for p in env["orch"].iterdir() if p.name.startswith(".")]


def test_report_write_failure_exits_2_with_nothing_in_the_database_and_the_alert_comes_again(env, monkeypatch, capsys):
    env["state"]["data"] = behind()
    real = fr.atomic_write

    def failing(path, text):
        raise OSError("disk full")
    monkeypatch.setattr(fr, "atomic_write", failing)
    assert fr.main(env["argv"] + ["--notify-agent", "fable"]) == 2
    cap = capsys.readouterr()
    assert cap.err.startswith("flowreport: error: cannot write") and "disk full" in cap.err and len(cap.err.splitlines()) == 1
    assert cap.out == ""  # nothing printed
    assert rows(env, "SELECT count(*) FROM sqlite_master") == [(0,)]  # rolled back, whatever was staged: not even the schema
    assert rows(env, "PRAGMA user_version") == [(0,)]  # the file is as new
    assert "ALERT flow_failed" in env["calls"][0][4] and "disk full" in env["calls"][0][4]
    monkeypatch.setattr(fr, "atomic_write", real)
    assert fr.main(at(env, NOW + H)) == 1  # the next run reports the same alert as new
    assert capsys.readouterr().out.count("ALERT origin_behind_hours master") == 1


def test_an_unexpected_exception_is_one_internal_error_line_and_exit_2(env, monkeypatch, capsys):
    def boom(*a, **kw):
        raise RuntimeError("two\nlines")
    monkeypatch.setattr(fr, "compute", boom)
    assert fr.main(env["argv"]) == 2
    err = capsys.readouterr().err
    assert err == "flowreport: internal error: RuntimeError: two lines\n" and "Traceback" not in err
    assert list(env["orch"].iterdir()) == []


def test_a_crash_between_the_report_write_and_the_commit_leaves_nothing_in_the_database(env, monkeypatch, capsys):
    env["state"]["data"] = behind()
    real = fr.atomic_write

    def crash_after_write(path, text):
        real(path, text)
        raise RuntimeError("bug")
    monkeypatch.setattr(fr, "atomic_write", crash_after_write)
    assert fr.main(env["argv"] + ["--notify-agent", "fable"]) == 2
    assert capsys.readouterr().err.startswith("flowreport: internal error: RuntimeError: bug")
    assert (env["orch"] / "flow-report.md").exists()  # the report is written, the database is not
    assert rows(env, "PRAGMA user_version") == [(0,)] and "ALERT flow_failed" in env["calls"][0][4]
    assert not [p for p in env["orch"].iterdir() if p.name.startswith(".") or p.name.endswith("-journal")]
    monkeypatch.setattr(fr, "atomic_write", real)
    assert fr.main(at(env, NOW + H)) == 1  # reported again


def test_a_failing_commit_is_exit_2_and_nothing_is_recorded(env, monkeypatch, capsys):
    env["state"]["data"] = behind()

    def fail(self):
        raise sqlite3.OperationalError("disk I/O error")
    real = fs.FlowStore._commit
    monkeypatch.setattr(fs.FlowStore, "_commit", fs._guard(fail))
    assert fr.main(env["argv"] + ["--notify-agent", "fable"]) == 2
    cap = capsys.readouterr()
    assert cap.err.startswith("flowreport: error: database ") and "disk I/O error" in cap.err and len(cap.err.splitlines()) == 1
    assert cap.out == "" and "ALERT flow_failed" in env["calls"][0][4]
    assert rows(env, "PRAGMA user_version") == [(0,)]
    monkeypatch.setattr(fs.FlowStore, "_commit", real)
    assert fr.main(at(env, NOW + H)) == 1


def test_a_crash_after_the_commit_keeps_the_run_and_the_alert_is_not_reported_twice(env, monkeypatch, capsys):
    env["state"]["data"] = behind()

    def crash(*a, **kw):
        raise RuntimeError("late bug")
    real = fr.notify
    monkeypatch.setattr(fr, "notify", crash)
    assert fr.main(env["argv"] + ["--notify-agent", "fable"]) == 2
    assert capsys.readouterr().err.startswith("flowreport: internal error: RuntimeError: late bug")
    assert rows(env, "SELECT count(*) FROM runs") == [(1,)] and rows(env, "SELECT count(*) FROM alert_episodes") == [(1,)]
    monkeypatch.setattr(fr, "notify", real)
    assert fr.main(at(env, NOW + H)) == 0  # committed: not new again (the contract: after the commit the alert counts as reported)


def test_keyboard_interrupt_is_not_swallowed(env, monkeypatch):
    def stop(*a, **kw):
        raise KeyboardInterrupt
    monkeypatch.setattr(fr, "compute", stop)
    with pytest.raises(KeyboardInterrupt):
        fr.main(env["argv"])


def test_dry_run_writes_nothing_and_sends_nothing(env, capsys):
    env["state"]["data"] = behind()
    assert fr.main(env["argv"] + ["--dry-run", "--notify-agent", "fable"]) == 1  # no database: every alert is new
    assert list(env["orch"].iterdir()) == []  # no database created
    assert env["calls"] == []
    assert "# Flow report" in capsys.readouterr().out


def test_dry_run_reads_the_database_read_only_to_decide_what_is_new(env, capsys):
    env["state"]["data"] = behind()
    assert fr.main(env["argv"]) == 1
    before = hashlib.sha256((env["orch"] / "flow.db").read_bytes()).hexdigest()
    md = (env["orch"] / "flow-report.md").read_text()
    capsys.readouterr()
    assert fr.main(at(env, NOW + H) + ["--dry-run"]) == 0  # in force, not new
    assert hashlib.sha256((env["orch"] / "flow.db").read_bytes()).hexdigest() == before
    assert (env["orch"] / "flow-report.md").read_text() == md and tree(env) == ["flow-report.md", "flow.db"]
    assert fr.main(at(env, NOW + 7 * H) + ["--dry-run"]) == 1  # past realert_hours: new again, still nothing written
    assert hashlib.sha256((env["orch"] / "flow.db").read_bytes()).hexdigest() == before


def test_dry_run_with_old_files_and_no_database_uses_the_old_state_and_renames_nothing(env, capsys):
    env["state"]["data"] = behind()
    (env["orch"] / "flow-state.json").write_text(json.dumps({"alerts": {"origin_behind_hours master": NOW - H}}))
    assert fr.main(env["argv"] + ["--dry-run"]) == 0
    assert tree(env) == ["flow-state.json"]


def test_notify_called_once_with_new_alerts(env):
    env["state"]["data"] = behind()
    assert fr.main(env["argv"] + ["--notify-agent", "fable"]) == 1
    assert len(env["calls"]) == 1
    cmd = env["calls"][0]
    assert cmd[:4] == ["herdr", "agent", "prompt", "fable"]
    assert "ALERT origin_behind_hours master" in cmd[4] and str(env["orch"] / "flow-report.md") in cmd[4]
    os.utime(env["orch"] / "flow-report.md", (NOW + H, NOW + H))
    # not again while the alert is not new
    assert fr.main(env["argv"][:-1] + [str(NOW + H), "--notify-agent", "fable"]) == 0
    assert len(env["calls"]) == 1


def test_notify_not_called_without_option_or_without_alerts(env):
    env["state"]["data"] = behind()
    fr.main(env["argv"])
    assert env["calls"] == []
    os.utime(env["orch"] / "flow-report.md", (NOW, NOW))
    env["state"]["data"] = data()
    assert fr.main(env["argv"] + ["--notify-agent", "fable"]) == 0
    assert env["calls"] == []


def test_notify_caps_at_six_lines():
    calls = []
    orig = fr._run
    fr._run = lambda cmd, cwd=None, **kw: (calls.append(cmd), (0, "", ""))[1]
    try:
        fr.notify("fable", [f"ALERT k s{i}: t" for i in range(9)], "/x/flow-report.md")
    finally:
        fr._run = orig
    text = calls[0][4]
    assert text.count("ALERT k") == 6 and "+3 more" in text


def test_notify_failure_is_only_a_warning(env, monkeypatch, capsys):
    env["state"]["data"] = behind()
    monkeypatch.setattr(fr, "_run", lambda cmd, cwd=None, **kw: (1, "", "no such agent"))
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
    "thresholds: {coder_idle_minutes: broken}\n", "thresholds: broken\n", "thresholds: [1, 2]\n", "thresholds: {coder_idle_minutes: -1}\n",
    "thresholds: {coder_idle_minutes: .nan}\n", "thresholds: {coder_idle_minutes: .inf}\n", "thresholds: {coder_idle_minutes: true}\n",
    "thresholds: {coder_idle_minutes: null}\n", "thresholds: {coder_idle_minutes: [5]}\n", "realert_hours: soon\n", "realert_hours: -2\n",
    "realert_hours: .nan\n", "realert_hours: null\n", "history_full_days: soon\n", "history_full_days: -1\n", "history_full_days: .nan\n",
    "history_full_days: .inf\n", "history_full_days: true\n", "history_full_days: null\n", "history_full_days: [3]\n", "history_full_days: 1" + "0" * 400 + "\n", "branches: farmhits\n", "branches: [a, b]\n", "branches: {lane1: 5}\n",
    "branches: {lane1: ''}\n", "thresholds: {coder_idle_minutes: 1" + "0" * 400 + "}\n", "realert_hours: 1" + "0" * 400 + "\n", "branches: {1: x}\n", "nonsense: 1\n", "- a\n- b\n", "just a string\n", "{ unclosed: [\n",
    "realert_minutes: [30]\n", "realert_minutes: {1: 30}\n",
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
    for text, hours, days in (("", 6, 30), ("thresholds:\nrealert_hours: 0\nbranches:\nhistory_full_days: 0\n", 0, 0)):
        p.write_text(text)
        assert fr.load_config(p) == (fr.DEFAULTS, hours, {}, days, fr.DEFAULT_REALERT_MINUTES)
    p.write_text("thresholds: {changes_rate_last10: 0.5, coder_idle_minutes: 7}\n")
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
            return subprocess.CompletedProcess(cmd, 0, "", "")
        return f
    for missing in ("servbot", "git"):
        monkeypatch.setattr(fr.subprocess, "run", fake_run(missing))
        monkeypatch.setattr(fr, "main_checkout", lambda: str(repo))
        rc = fr.main(["--repo", str(repo), "--config", str(tmp_path / "none.yaml"), "--now", str(NOW)])
        err = capsys.readouterr().err
        if missing == "servbot":
            md = (repo / ".team/orch/flow-report.md").read_text()
            assert rc == 1 and "cannot run servbot" in md and "## 6. Push and gate" in md
        else:
            assert rc == 2 and err.startswith("flowreport: error: cannot run git") and len(err.strip().splitlines()) == 1
    # no --repo: main_checkout itself needs git (the real main_checkout, so undo the replacement above)
    monkeypatch.undo()
    monkeypatch.setattr(fr.subprocess, "run", fake_run("git"))
    assert fr.main(["--now", str(NOW)]) == 2
    assert "cannot run git" in capsys.readouterr().err


@pytest.mark.parametrize("bad", [
    '{"not": "a list"}', '[1]', '[{}]', '[{"id":"t1","state":"odd"}]',
    '[{"id":"dup","state":"done"},{"id":"dup","state":"done"}]', '[', '',
])
def test_servbot_unread_input(env, monkeypatch, capsys, bad):
    monkeypatch.undo()
    repo = Path(env["argv"][1])
    (repo / "config").mkdir()
    (repo / "config/servbot.yaml").write_text("panes: {}")
    monkeypatch.setattr(fr, "_run", lambda cmd, cwd=None, **kw: (0, bad if cmd[0] == "servbot" else "", ""))
    assert fr.main(env["argv"]) == 1
    md = (env["orch"] / "flow-report.md").read_text()
    assert "## 6. Push and gate" in md and md.count("ALERT servbot_unread") == 3


def test_idle_section_leads_with_the_current_state_and_labels_paused_time():
    idle_run = data(tasks=[task("a", started=NOW - 5 * H, finished=NOW - 4 * H), task("b", state="running", started=NOW - 2 * H)])
    idle_gap = data(tasks=[task("a", started=NOW - 5 * H, finished=NOW - 4 * H), task("b", started=NOW - 3 * H, finished=NOW - 2 * H)])
    lines = [l for d in (idle_run, idle_gap) for l in fr.render_md(*run(d)[:1], [], NOW).splitlines() if l.startswith("- laneA")]
    assert lines[0].startswith("- laneA: a task is running; window gaps (include paused time): 1, total 2h00m, worst 2h00m")
    assert lines[1].startswith("- laneA: nothing running for 2h00m (0 queued); window gaps (include paused time): 1, total 1h00m")


def test_help_is_exit_0(capsys):
    assert fr.main(["--help"]) == 0


def test_load_config_defaults_and_override(tmp_path):
    th, realert, br, hist, per_key = fr.load_config(tmp_path / "missing.yaml")
    assert th == fr.DEFAULTS and realert == 6 and br == {} and hist == 30
    assert per_key == dict.fromkeys(("coder_starved_minutes", "coder_type_queue_below", "orch_context_tokens"), 30)
    p = tmp_path / "c.yaml"
    p.write_text("thresholds: {coder_idle_minutes: 5, review_changes_max_age_hours: 48}\n"
                 "realert_hours: 2\nbranches: {lane1: farmhits}\nhistory_full_days: 9.5\n"
                 "realert_minutes: {coder_starved_minutes: 45, origin_behind_hours: 60}\n")
    th, realert, br, hist, overrides = fr.load_config(p)
    assert th["coder_idle_minutes"] == 5 and th["lane_unmerged_hours"] == 12 and realert == 2 and br == {"lane1": "farmhits"} and hist == 9.5
    assert th["review_changes_max_age_hours"] == 48
    assert overrides == {**per_key, "coder_starved_minutes": 45, "origin_behind_hours": 60}


def test_shipped_config_matches_defaults():
    th, realert, br, hist, per_key = fr.load_config(ROOT / "config" / "flowreport.yaml")
    assert th == fr.DEFAULTS and realert == 6 and br == {"lane1": "farmhits"} and hist == fr.DEFAULT_HISTORY_FULL_DAYS
    assert per_key == {"coder_starved_minutes": 120, "coder_type_queue_below": 30, "orch_context_tokens": 30, "accepted_realert_hours": 6}


@pytest.mark.parametrize("value", ["0", "-2", "1.5", "30.0", "true", "'30'", "null"])
def test_bad_realert_minutes_value_is_a_config_error(env, value, capsys):
    Path(env["argv"][5]).write_text(f"realert_minutes: {{coder_starved_minutes: {value}}}\n")
    assert fr.main(env["argv"]) == 2
    assert "realert_minutes.coder_starved_minutes must be a positive integer" in capsys.readouterr().err
    assert tree(env) == []


def test_realert_minutes_accepts_emitted_key(tmp_path):
    config = tmp_path / "flowreport.yaml"
    config.write_text("realert_minutes: {review_ready: 45}\n")
    *_, intervals = fr.load_config(config)
    assert intervals["review_ready"] == 45


def test_realert_minutes_rejects_misspelled_key(tmp_path):
    config = tmp_path / "flowreport.yaml"
    config.write_text("realert_minutes: {review_readdy: 45}\n")
    with pytest.raises(fr.CollectError, match=r"unknown realert_minutes key 'review_readdy'; known keys: .*\breview_ready\b"):
        fr.load_config(config)


def test_realert_minutes_readme_lists_all_alert_keys():
    readme = (ROOT / "tools/orch/README.md").read_text(encoding="utf-8")
    # The paragraph introducing realert_minutes is followed by the list of keys.
    key_list = re.search(r"(?m)^[^\n]*`realert_minutes`[^\n]*\n(?:[^\n]+\n)*\n((?:- [^\n]+\n)+)", readme)
    assert key_list, "Expected a bullet list after the realert_minutes paragraph"
    documented_keys = set(re.findall(r"`([^`\n]+)`", key_list[1]))
    assert documented_keys == fr.ALERT_KEYS


def test_atomic_write_leaves_no_temp(tmp_path):
    fr.atomic_write(tmp_path / "x.md", "hello\n")
    assert [p.name for p in tmp_path.iterdir()] == ["x.md"]


# ---- the first run on the old files ------------------------------------------------------------------------------------------------

def stamp(t):
    return time.strftime("%Y-%m-%d %H:%M:%S", time.localtime(t))


def old_files(env, last=None):
    (env["orch"] / "flow-state.json").write_text(json.dumps({"alerts": {"origin_behind_hours master": NOW - H if last is None else last}}))
    (env["orch"] / "flow-alerts.log").write_text(f"{stamp(NOW - 5 * H)} ALERT origin_behind_hours master: old text\n"
                                                 f"{stamp(NOW - H)} ALERT origin_behind_hours master: second\nnot a log line\n\x00 bad\n")
    (env["orch"] / "flow-report.json").write_text("{}")


def test_first_run_imports_the_old_files_in_one_transaction_and_renames_them(env, capsys):
    env["state"]["data"] = behind()
    old_files(env)
    assert fr.main(env["argv"]) == 0  # in force in the old state: not reported twice
    cap = capsys.readouterr()
    assert cap.out == "" and "2 line(s) of flow-alerts.log did not parse" in cap.err and len(cap.err.splitlines()) == 1
    assert rows(env, "SELECT time, kind, text FROM alert_events ORDER BY time") == [
        (float(int(NOW - 5 * H)), "new", "old text"), (float(int(NOW - H)), "new", "second")]
    assert rows(env, "SELECT count(*) FROM runs") == [(1,)]
    assert rows(env, "SELECT last_reported FROM alert_episodes") == [(NOW - H,)]
    assert tree(env) == ["flow-alerts.log.imported", "flow-report.json.imported", "flow-report.md", "flow-state.json.imported", "flow.db"]
    # a second run imports nothing, even with new old-style files lying there
    (env["orch"] / "flow-state.json").write_text('{"alerts": {"x y": 1}}')
    assert fr.main(at(env, NOW + H)) == 0
    assert (env["orch"] / "flow-state.json").exists() and rows(env, "SELECT count(*) FROM alert_events") == [(2,)]
    assert rows(env, "SELECT count(*) FROM alert_episodes") == [(1,)]


def test_first_run_clears_an_imported_alert_that_no_longer_holds(env):
    env["state"]["data"] = data(ahead=0)
    old_files(env)
    assert fr.main(env["argv"]) == 0
    assert rows(env, "SELECT cleared FROM alert_episodes") == [(NOW,)]
    assert rows(env, "SELECT kind FROM alert_events ORDER BY id")[-1] == ("cleared",)


def test_a_rename_that_exists_is_never_overwritten(env):
    old_files(env)
    (env["orch"] / "flow-state.json.imported").write_text("earlier")
    assert fr.main(env["argv"]) == 0
    assert (env["orch"] / "flow-state.json.imported").read_text() == "earlier" and (env["orch"] / "flow-state.json.imported.1").exists()


@pytest.mark.parametrize("state_text, log_bytes", [
    ('{"alerts": {"origin_behind_hours master": "x"}}\x00', b"\x00\x00\x00"),
    ("\x00", b"2026-99-99 99:99:99 ALERT a b: c\n"),
    ('{"alerts": {"a\\u0000b c": 1}}', b"\xff\xfe\n" * 5),
    ("[1, 2", b"ALERT only\n"),
])
def test_malformed_old_files_never_stop_the_run(env, state_text, log_bytes, capsys):
    env["state"]["data"] = behind()
    (env["orch"] / "flow-state.json").write_text(state_text)
    (env["orch"] / "flow-alerts.log").write_bytes(log_bytes)
    assert fr.main(env["argv"]) == 1  # the damaged state loses its entries: the alert is new
    assert rows(env, "SELECT count(*) FROM runs") == [(1,)]
    assert (env["orch"] / "flow-state.json.imported").exists() and (env["orch"] / "flow-alerts.log.imported").exists()


def test_old_files_that_are_directories_do_not_stop_the_run(env):
    (env["orch"] / "flow-state.json").mkdir()
    (env["orch"] / "flow-alerts.log").mkdir()
    assert fr.main(env["argv"]) == 0
    assert (env["orch"] / "flow-state.json.imported").is_dir()


def test_a_failed_first_run_does_not_rename_the_old_files_and_imports_again(env, monkeypatch):
    env["state"]["data"] = behind()
    old_files(env)
    real = fr.atomic_write
    monkeypatch.setattr(fr, "atomic_write", lambda p, t: (_ for _ in ()).throw(OSError("full")))
    assert fr.main(env["argv"]) == 2
    assert {"flow-state.json", "flow-alerts.log", "flow-report.json"} <= set(tree(env)) and rows(env, "PRAGMA user_version") == [(0,)]
    monkeypatch.setattr(fr, "atomic_write", real)
    assert fr.main(env["argv"]) == 0  # imported now: nothing new
    assert rows(env, "SELECT count(*) FROM alert_events") == [(2,)]


# ---- history is thinned --------------------------------------------------------------------------------------------------------------

def noon(offset_days=0):
    base = time.mktime(time.strptime(time.strftime("%Y-%m-%d", time.localtime(NOW)) + " 12:00", "%Y-%m-%d %H:%M"))
    return base + offset_days * 86400


def test_history_older_than_the_limit_keeps_the_last_run_of_each_day_once_a_day(env):
    env["state"]["data"] = behind()
    for day in (-40, -39):
        for h in (0, 1, 2):
            assert fr.main(at(env, noon(day) + h * H)) in (0, 1)
    assert rows(env, "SELECT count(*) FROM runs") == [(6,)]  # all inside their own 30 days when they ran
    assert fr.main(at(env, noon(0))) in (0, 1)
    runs = [r[0] for r in rows(env, "SELECT time FROM runs ORDER BY time")]
    assert runs == [noon(-40) + 2 * H, noon(-39) + 2 * H, noon(0)]
    assert rows(env, "SELECT count(*) FROM metrics WHERE time = ?", noon(-40)) == [(0,)]
    assert rows(env, "SELECT count(*) FROM metrics WHERE time = ?", noon(-40) + 2 * H)[0][0] > 20  # the kept run keeps its metrics
    # thinned once a day: an old run added now survives a second run the same day, and goes the next day
    con = sqlite3.connect(str(env["orch"] / "flow.db"))
    con.execute("INSERT INTO runs (time, window_hours, figures) VALUES (?, 24, '{}')", (noon(-40) + 3 * H,))
    con.commit()
    con.close()
    fr.main(at(env, noon(0) + H))
    assert rows(env, "SELECT count(*) FROM runs WHERE time = ?", noon(-40) + 3 * H) == [(1,)]
    fr.main(at(env, noon(1)))
    assert rows(env, "SELECT count(*) FROM runs WHERE time = ?", noon(-40) + 3 * H) == [(1,)]  # a day's last run is the newest: this one is it
    assert rows(env, "SELECT count(*) FROM runs WHERE time = ?", noon(-40) + 2 * H) == [(0,)]


def test_alert_episodes_and_events_are_never_thinned(env):
    env["state"]["data"] = data(ahead=2, last_push=noon(-90) - 9 * H)
    assert fr.main(at(env, noon(-90))) == 1
    env["state"]["data"] = data(ahead=0)
    assert fr.main(at(env, noon(0))) == 0
    assert rows(env, "SELECT count(*) FROM alert_episodes") == [(1,)] and rows(env, "SELECT count(*) FROM alert_events") == [(2,)]
    assert rows(env, "SELECT count(*) FROM runs") == [(2,)]  # the old run is the last of its day: kept; so is the new one


# ---- reading it back -----------------------------------------------------------------------------------------------------------------

def test_history_prints_time_value_lines_oldest_first(env, capsys):
    for i in range(3):
        env["state"]["data"] = data(ahead=0, last_push=NOW - H)
        fr.main(at(env, NOW + i * H))
    capsys.readouterr()
    assert fr.main(["--orch-dir", str(env["orch"]), "--history", "push_gate.hours_since_push", "--now", str(NOW + 3 * H)]) == 0
    lines = capsys.readouterr().out.splitlines()
    assert [l.split(" ", 2)[2] for l in lines] == ["1", "2", "3"] and lines[0].startswith(stamp(NOW)[:10])
    assert lines[0].split(" ")[0:2] == stamp(NOW).split(" ")
    assert fr.main(["--orch-dir", str(env["orch"]), "--history", "push_gate.hours_since_push", "--days", "0.0001", "--now", str(NOW + 99 * H)]) == 0
    assert capsys.readouterr().out == ""  # known key, nothing in the window
    assert fr.main(["--orch-dir", str(env["orch"]), "--history", "push_gate.hours_since_pus"]) == 2
    err = capsys.readouterr().err
    assert err.startswith("flowreport: error: unknown metric key") and "push_gate.hours_since_push" in err and len(err.splitlines()) == 1
    assert fr.main(["--orch-dir", str(env["orch"]), "--history", "zzzzzzzzzzzz"]) == 2
    assert "no known key resembles it" in capsys.readouterr().err


def test_alerts_prints_the_events_in_the_old_log_form(env, capsys):
    env["state"]["data"] = behind()
    fr.main(env["argv"])
    env["state"]["data"] = data(ahead=0)
    fr.main(at(env, NOW + H))
    capsys.readouterr()
    assert fr.main(["--orch-dir", str(env["orch"]), "--alerts"]) == 0
    lines = capsys.readouterr().out.splitlines()
    assert lines[0].startswith(stamp(NOW) + " ALERT origin_behind_hours master: ") and lines[1].startswith(stamp(NOW + H) + " CLEARED origin_behind_hours master: ")
    assert fr.main(["--orch-dir", str(env["orch"]), "--alerts", "--days", "1", "--now", str(NOW + 30 * H)]) == 0
    assert capsys.readouterr().out == ""


def test_json_prints_the_newest_run_and_the_alerts_in_force(env, capsys):
    env["state"]["data"] = behind()
    fr.main(env["argv"])
    fr.main(at(env, NOW + H))
    capsys.readouterr()
    assert fr.main(["--orch-dir", str(env["orch"]), "--json"]) == 0
    doc = json.loads(capsys.readouterr().out)
    assert doc["time"] == NOW + H and doc["figures"]["push_gate"]["ahead"] == 2 and doc["new_alerts"] == []
    assert [(a["key"], a["subject"]) for a in doc["alerts"]] == [("origin_behind_hours", "master")]


@pytest.mark.parametrize("flag", [["--history", "a.b"], ["--alerts"], ["--json"]])
def test_reading_without_a_database_is_one_line_exit_2_and_creates_none(env, flag, capsys):
    assert fr.main(["--orch-dir", str(env["orch"]), *flag]) == 2
    err = capsys.readouterr().err
    assert err.startswith("flowreport: error: database ") and len(err.splitlines()) == 1 and list(env["orch"].iterdir()) == []
    (env["orch"] / "flow.db").write_bytes(b"")  # an empty file is no database either
    assert fr.main(["--orch-dir", str(env["orch"]), *flag]) == 2 and (env["orch"] / "flow.db").stat().st_size == 0


def test_reading_needs_no_write_access(env, capsys):
    fr.main(env["argv"])
    (env["orch"] / "flow.db").chmod(0o400)
    env["orch"].chmod(0o500)
    try:
        assert fr.main(["--orch-dir", str(env["orch"]), "--json"]) == 0
    finally:
        env["orch"].chmod(0o700)
        (env["orch"] / "flow.db").chmod(0o600)


def test_the_old_json_path_option_is_gone_and_usage_errors_are_exit_2(env, capsys):
    assert fr.main(env["argv"] + ["--json", "x.json"]) == 2
    assert fr.main(env["argv"] + ["--days", "3"]) == 2
    assert fr.main(["--orch-dir", str(env["orch"]), "--history", "k", "--days", "0"]) == 2
    assert fr.main(["--orch-dir", str(env["orch"]), "--alerts", "--json"]) == 2
    assert fr.main(["--orch-dir", str(env["orch"]), "--alerts", "--dry-run"]) == 2


# ---- the report's Trend section ------------------------------------------------------------------------------------------------------

def test_trend_section_lists_the_last_seven_days_with_a_run_in_under_12_lines(env):
    for i in range(9):
        env["state"]["data"] = data(ahead=0, last_push=noon(-8 + i) - (i + 1) * H, **open_tip(30))
        fr.main(at(env, noon(-8 + i)))
    md = (env["orch"] / "flow-report.md").read_text().splitlines()
    i = next(n for n, l in enumerate(md) if l.startswith("## 7. Trend"))
    sec = [l for l in md[i:] if l.strip()]
    assert len(sec) <= 11 and sec[1].count("|") == 9  # 7 days + the metric column
    hours = next(l for l in sec if "hours since the last push" in l)
    assert hours.split("|")[2:9] == [f" {n}.0h " for n in range(3, 10)]
    assert next(l for l in sec if "unmerged commits" in l).split("|")[2:9] == [" 2 "] * 7


def test_trend_is_in_the_report_without_a_database_and_the_report_needs_none(env):
    fr.main(env["argv"])
    md = (env["orch"] / "flow-report.md").read_text()
    assert "## 7. Trend" in md and "`reviews.last10.rate`" in md
    f, a = run(data())
    assert "7. Trend" not in fr.render_md(f, a, NOW)  # render_md is plain data: the trend is an argument


# ---- the storage class is the boundary for what the database can do wrong ------------------------------------------------------------

def one_line_error(capsys, prefix="flowreport: error: "):
    err = capsys.readouterr().err
    assert err.startswith(prefix) and len(err.splitlines()) == 1 and "Traceback" not in err, err
    return err


def test_orch_missing_is_one_line_exit_2(env, capsys, tmp_path):
    argv = ["--repo", str(tmp_path), "--orch-dir", str(tmp_path / "nowhere"), "--config", env["argv"][5], "--now", str(NOW)]
    assert fr.main(argv) == 2
    one_line_error(capsys)


@pytest.mark.skipif(os.geteuid() == 0, reason="root can write anywhere")
def test_orch_not_writable_is_one_line_exit_2(env, capsys):
    env["orch"].chmod(0o500)
    try:
        assert fr.main(env["argv"]) == 2
        one_line_error(capsys)
        assert list(env["orch"].iterdir()) == []
    finally:
        env["orch"].chmod(0o700)


def test_the_database_path_is_a_directory(env, capsys):
    (env["orch"] / "flow.db").mkdir()
    assert fr.main(env["argv"]) == 2
    one_line_error(capsys)
    for flag in (["--json"], ["--alerts"], ["--history", "k"]):
        assert fr.main(["--orch-dir", str(env["orch"]), *flag]) == 2
        one_line_error(capsys)
    assert fr.main(env["argv"] + ["--dry-run"]) == 2
    one_line_error(capsys)


def test_a_file_that_is_not_a_database(env, capsys):
    junk = b"this is not a database " * 40
    (env["orch"] / "flow.db").write_bytes(junk)
    for argv in (env["argv"], env["argv"] + ["--dry-run"], ["--orch-dir", str(env["orch"]), "--json"]):
        assert fr.main(argv) == 2
        assert "not a database" in one_line_error(capsys)
    assert (env["orch"] / "flow.db").read_bytes() == junk and not (env["orch"] / "flow-report.md").exists()


def test_a_database_with_a_newer_version_is_never_rewritten(env, capsys):
    fr.main(env["argv"])
    con = sqlite3.connect(str(env["orch"] / "flow.db"))
    con.execute("PRAGMA user_version = 7")
    con.close()
    before = (env["orch"] / "flow.db").read_bytes()
    md = (env["orch"] / "flow-report.md").read_text()
    for argv in (at(env, NOW + H), at(env, NOW + H) + ["--dry-run"], ["--orch-dir", str(env["orch"]), "--alerts"]):
        assert fr.main(argv) == 2
        assert "schema version 7" in one_line_error(capsys)
    assert (env["orch"] / "flow.db").read_bytes() == before and (env["orch"] / "flow-report.md").read_text() == md


def test_a_schema_without_a_version_is_not_ours(env, capsys):
    con = sqlite3.connect(str(env["orch"] / "flow.db"))
    con.execute("CREATE TABLE other (x)")
    con.commit()
    con.close()
    assert fr.main(env["argv"]) == 2
    assert "not a flow database" in one_line_error(capsys)
    assert rows(env, "SELECT name FROM sqlite_master") == [("other",)]


@pytest.mark.parametrize("table", ["runs", "metrics", "alert_episodes", "alert_events", "meta", "retro_log", "retro_classes"])
def test_a_table_missing_from_a_version_2_database(env, table, capsys):
    fr.main(env["argv"])
    con = sqlite3.connect(str(env["orch"] / "flow.db"))
    con.execute(f"DROP TABLE {table}")
    con.commit()
    con.close()
    for argv in (at(env, NOW + H), at(env, NOW + H) + ["--dry-run"], ["--orch-dir", str(env["orch"]), "--json"]):
        assert fr.main(argv) == 2
        assert f"table {table} is missing" in one_line_error(capsys)
    assert rows(env, "PRAGMA user_version") == [(2,)]  # not repaired, not rewritten


def test_a_table_with_the_wrong_columns_is_an_error_not_a_traceback(env, capsys):
    fr.main(env["argv"])
    con = sqlite3.connect(str(env["orch"] / "flow.db"))
    con.execute("DROP TABLE metrics")
    con.execute("CREATE TABLE metrics (x)")
    con.commit()
    con.close()
    assert fr.main(at(env, NOW + H)) == 2
    one_line_error(capsys)
    assert rows(env, "SELECT count(*) FROM runs") == [(1,)]  # the run of the failed attempt was rolled back


def test_a_locked_database_is_one_line_exit_2_after_the_busy_timeout(env, monkeypatch, capsys):
    env["state"]["data"] = behind()
    fr.main(env["argv"])
    capsys.readouterr()
    monkeypatch.setattr(fs, "BUSY_TIMEOUT", 0.05)  # the test hook: the real one is 30 s
    other = sqlite3.connect(str(env["orch"] / "flow.db"), isolation_level=None)
    try:
        other.execute("BEGIN IMMEDIATE")  # a writer: readers still read, another writer is locked out
        t0 = time.monotonic()
        assert fr.main(at(env, NOW + H)) == 2
        assert time.monotonic() - t0 < 25 and "locked" in one_line_error(capsys)
        assert fr.main(at(env, NOW + H) + ["--dry-run"]) == 0  # a writer lock does not stop a reader
        other.execute("ROLLBACK")
        other.execute("BEGIN EXCLUSIVE")  # nobody may read
        capsys.readouterr()
        for argv in (at(env, NOW + H), at(env, NOW + H) + ["--dry-run"], ["--orch-dir", str(env["orch"]), "--alerts"]):
            assert fr.main(argv) == 2
            assert "locked" in one_line_error(capsys)
    finally:
        other.close()
    assert rows(env, "SELECT count(*) FROM runs") == [(1,)]
    monkeypatch.setattr(fs, "BUSY_TIMEOUT", 30.0)
    assert fr.main(at(env, NOW + H)) == 0  # the lock is gone: the run works


def test_the_database_is_created_with_mode_0600_whatever_the_umask(env):
    old = os.umask(0)
    try:
        fr.main(env["argv"])
    finally:
        os.umask(old)
    assert (env["orch"] / "flow.db").stat().st_mode & 0o777 == 0o600


def test_what_is_left_after_the_single_pass_is_a_store_error(env, capsys):
    """flowstore itself still refuses unencodable text with one StoreError (the pass in _main is what keeps it from getting there)."""
    store = fs.FlowStore.open_rw(env["orch"] / "flow.db")
    try:
        with pytest.raises(fs.StoreError):
            with store.transaction():
                store.stage_run(NOW, 24, "{}", {}, [("k", "s", "bad \ud800 text")], lambda f: ([("k", "s", "t")], {("k", "s"): "new"}), 30)
        assert rows(env, "SELECT count(*) FROM sqlite_master") == [(0,)]
    finally:
        store.close()


def test_safe_text_escapes_what_cannot_be_stored_and_doubles_the_backslash():
    assert fs.safe_text("bad \ud800 text") == "bad \\ud800 text"
    assert fs.safe_text("a\x00b") == "a\\x00b"
    assert fs.safe_text("plain é ✓") == "plain é ✓"
    assert fs.safe_text("a\\b") == "a\\\\b"
    assert fs.safe_text("\\ud800") == "\\\\ud800"  # the six literal characters differ from the lone surrogate's escape
    assert fs.safe_data({"k\ud800": ["v\udfff", ("t\x00", 1, None)], 3: 2.5}) == {"k\\ud800": ["v\\udfff", ("t\\x00", 1, None)], 3: 2.5}


def _unescape(text):
    """The decoder of safe_text: after a backslash comes `\\`, `uXXXX` or `x00`; anything else is a bug in the escape."""
    out, i = [], 0
    while i < len(text):
        if text[i] != "\\":
            out.append(text[i])
            i += 1
        elif text[i + 1] == "\\":
            out.append("\\")
            i += 2
        elif text[i + 1] == "u":
            out.append(chr(int(text[i + 2:i + 6], 16)))
            i += 6
        else:
            assert text[i + 1:i + 4] == "x00"
            out.append("\x00")
            i += 4
    return "".join(out)


AWKWARD = ["", "\\", "\\\\", "\\ud800", "\ud800", "\\\ud800", "\ud800\\", "\\x00", "\x00", "\\\x00", "\x00\\x00", "\\u", "\\u12", "\\x",
           "\\x0", "\ud800\udc00", "\udc00\ud800", "a\\ud800b", "plain é ✓", "\U0001F600", "\\\\\\", "lane\ud800x\x00", "\udfff\\udfff"]


def test_safe_text_is_injective_and_round_trips():
    out = [fs.safe_text(t) for t in AWKWARD]
    assert len(set(out)) == len(set(AWKWARD))  # no two different inputs give one output
    for t, o in zip(AWKWARD, out):
        assert fs.storable(o) and _unescape(o) == t
        o.encode("utf-8")


def test_safe_data_keeps_two_keys_that_only_the_old_escape_would_have_merged():
    d = {"lane\ud800": 1, "lane\\ud800": 2, "lane\x00": 3, "lane\\x00": 4}
    assert len(fs.safe_data(d)) == 4 and sorted(fs.safe_data(d).values()) == [1, 2, 3, 4]


def _two_lanes(first, second, both):
    """Open tips for the lane names given, each old enough for the unmerged-hours alert."""
    d = data(**open_tip(30))
    names = [first, second] if both else [first]
    d["tips"] = [dict(open_tip(30)["tips"][0], id="t%d" % i, lane=n) for i, n in enumerate(names)]
    d["tip_commits"] = {"t%d" % i: [NOW - 30 * H, NOW - H] for i in range(len(names))}
    d["lanes"] = {n: "br%d" % i for i, n in enumerate(names)}
    return d


@pytest.mark.parametrize("odd, literal", [("lane\ud800", "lane\\ud800"), ("lane\x00", "lane\\x00")])
def test_two_lanes_whose_names_differ_only_in_the_odd_character_keep_two_rows_and_two_alerts(env, capsys, odd, literal):
    env["state"]["data"] = _two_lanes(odd, literal, both=False)
    assert fr.main(env["argv"]) == 1
    capsys.readouterr()
    env["state"]["data"] = _two_lanes(odd, literal, both=True)
    assert fr.main(env["argv"]) == 1  # the second lane's alert is new, not taken for the first lane's
    cap = capsys.readouterr()
    assert cap.out.count("ALERT lane_unmerged_hours ") == 1 and fs.safe_text(literal) in cap.out
    news = rows(env, "SELECT subject FROM alert_events WHERE kind = 'new' ORDER BY subject")
    assert sorted(s for (s,) in news) == sorted([fs.safe_text(odd), fs.safe_text(literal)])
    assert rows(env, "SELECT count(*) FROM alert_episodes WHERE key = 'lane_unmerged_hours' AND cleared IS NULL") == [(2,)]


def test_a_lone_surrogate_in_a_lane_name_does_not_stop_the_run(env, capsys):
    d = data(**open_tip(30))
    d["tips"][0]["lane"] = "lane\ud800x\x00"
    d["lanes"] = {"lane\ud800x\x00": "brA"}
    d["tasks"] = [task("t\ud800", lane="lane\ud800x\x00", started=NOW - 3 * H, finished=NOW - 2 * H)]
    env["state"]["data"] = d
    assert fr.main(env["argv"]) == 1  # the lane's unmerged-hours alert is new
    cap = capsys.readouterr()
    assert cap.out.startswith("ALERT lane_unmerged_hours lane\\ud800x\\x00: ") and "error" not in cap.err
    assert ("lane_unmerged_hours", "lane\\ud800x\\x00", "new") in rows(env, "SELECT key, subject, kind FROM alert_events")
    assert "lane\\ud800x" in (env["orch"] / "flow-report.md").read_text()
    assert any("lane\\ud800x" in k for (k,) in rows(env, "SELECT key FROM metrics"))
    assert rows(env, "SELECT count(*) FROM runs") == [(1,)]


def test_a_lone_surrogate_in_a_review_finding_line_does_not_stop_the_run(env, capsys):
    d = behind()
    d["tasks"] = [task("r1", role="review", state="done", finished=NOW - H, report="/x")]
    d["reviews_text"] = {"r1": "# Review\n\n**P1 `a.py:1`:** bad \ud800 finding \x00 here\n\nSTATUS: CHANGES REQUESTED\n"}
    env["state"]["data"] = d
    assert fr.main(env["argv"]) == 1
    assert "error" not in capsys.readouterr().err
    assert rows(env, "SELECT count(*) FROM runs") == [(1,)]
    assert "\ud800" not in (env["orch"] / "flow-report.md").read_text()


def test_an_old_state_entry_with_a_lone_surrogate_is_skipped_and_counted_the_rest_imported(env, capsys):
    env["state"]["data"] = behind()
    (env["orch"] / "flow-state.json").write_text('{"alerts": {"bad\\ud800 subject": 1, "origin_behind_hours master": %s}}' % (NOW - H))
    assert fr.main(env["argv"]) == 0  # the valid entry is in force: nothing new
    cap = capsys.readouterr()
    assert cap.out == "" and "1 entry(ies) of flow-state.json could not be stored" in cap.err and len(cap.err.splitlines()) == 1
    assert rows(env, "SELECT key, subject, last_reported FROM alert_episodes") == [("origin_behind_hours", "master", NOW - H)]
    assert rows(env, "SELECT count(*) FROM runs") == [(1,)] and (env["orch"] / "flow-report.md").exists()
    assert tree(env) == ["flow-report.md", "flow-state.json.imported", "flow.db"]
    assert fr.main(at(env, NOW + H)) == 0  # and the next run is as normal


def test_an_old_state_with_only_a_bad_entry_still_delivers_new_alerts(env, capsys):
    env["state"]["data"] = behind()
    (env["orch"] / "flow-state.json").write_text('{"alerts": {"bad\\ud800 subject": 1}}')
    assert fr.main(env["argv"]) == 1
    cap = capsys.readouterr()
    assert cap.out.startswith("ALERT origin_behind_hours master: ") and "1 entry(ies)" in cap.err


def test_run_decodes_bytes_that_are_no_utf8(monkeypatch):
    import subprocess as sp

    def real(cmd, cwd=None, capture_output=True, timeout=None, **kw):  # Popen with the same decoding options is the real thing
        p = sp.Popen(cmd, cwd=cwd, stdout=sp.PIPE, stderr=sp.PIPE, **kw)
        out, err = p.communicate(timeout=timeout)
        return sp.CompletedProcess(cmd, p.returncode, out, err)
    monkeypatch.setattr(fr.subprocess, "run", real)
    assert fr._run(["printf", r"a\377b"]) == (0, "a\ufffdb", "")


# ---- m7-harden3: carried row 2 (orchestrator 2026-11-22): a carried CHANGES review is handled ---------------------------------
def local(stamp):
    """Epoch seconds of a local `YYYY-MM-DD HH:MM` (the carried-findings table's time column)."""
    return time.mktime(time.strptime(stamp, "%Y-%m-%d %H:%M"))


CARRIED_HEAD = "# Carried findings\n\n| time | review | disposition | status |\n|---|---|---|---|\n"


def carried_row(when, subject, status="carried"):
    return f"| {time.strftime('%Y-%m-%d %H:%M', time.localtime(when))} | {subject} | text | {status} |\n"


def test_harden3_row2_carried_reviews_from_the_table():
    """Row 2: a CHANGES review is carried when `.team/orch/carried-findings.md` has a row for it with status `carried` (its task's
    bare name as a whole token, an attempt when the row names one, the row written after the review finished, and the latest
    such review of that task); a `fix round` or `closed` row, a sibling name and a row before the review do not count."""
    r1, _ = review("mml-m7-harden2-r1-review", "mml-m7-harden2-r1", "changes", NOW - 2 * H)
    r2, _ = review("mml-m7-stgname13-r1-review", "mml-m7-stgname13-r1", "changes", NOW - 2 * H)
    r3, _ = review("mml-m7-ovlretry2-r1-review", "mml-m7-ovlretry2-r1", "changes", NOW - 2 * H)
    r4, _ = review("mml-m7-fnname8-r1-review", "mml-m7-fnname8-r1", "changes", NOW - 2 * H)
    r5, _ = review("mml-m7-harden20-r1-review", "mml-m7-harden20-r1", "changes", NOW - 2 * H)
    r6, _ = review("mml-m7-late1-r1-review", "mml-m7-late1-r1", "changes", NOW - 2 * H)
    text = (CARRIED_HEAD + carried_row(NOW - H, "harden2 review: 3 P2 + P3")
            + carried_row(NOW - H, "lane6 stgname13, lane4 stgsingle24 reviews")
            + carried_row(NOW - H, "ovlretry2 review 2 P2", status="fix round")
            + carried_row(NOW - H, "fnname8 r2 review P2")                        # another attempt than the review's
            + carried_row(NOW - 3 * H, "late1 review P3"))                        # written before this review finished
    tasks = [r1, r2, r3, r4, r5, r6]
    assert fr.carried_reviews(tasks, text, {}) == {r1["id"], r2["id"]}
    # a later CHANGES review of the same task, after the row, is not carried by it
    r1b, _ = review("mml-m7-harden2-r1-review2", "mml-m7-harden2-r1", "changes", NOW - 0.5 * H)
    assert fr.carried_reviews(tasks + [r1b], text, {}) == {r1["id"], r2["id"]}
    assert fr.carried_reviews(tasks, None, {}) == set()                           # no table: nothing carried


@pytest.mark.parametrize("status, ok", [("carried -> harden6", True), ("carried → harden6", True), ("Carried (harden6)", True),
                                         ("carried", True), ("carried-over", False), ("not carried", False),
                                         ("resolved", False), ("fix round", False)])
def test_harden6_row3_a_carried_status_with_a_target(status, ok):
    """m7-harden6 r1 row 3 (orchestrator 2026-11-23 05:00: a `carried -> harden6` row was ignored): a status cell that starts
    with the word `carried` carries the review; another word, or `carried` inside a longer word, does not."""
    r, _ = review("mml-m7-harden5-r1-review", "mml-m7-harden5-r1", "changes", NOW - 2 * H)
    text = CARRIED_HEAD + carried_row(NOW - H, "harden5 r1 review (-> harden6) 2 P2", status=status)
    assert fr.carried_reviews([r], text, {}) == ({r["id"]} if ok else set())


def test_harden3_row2_carried_reviews_from_the_next_brief():
    """Row 2: or the next task's brief (created after the review finished) has an `Also first (carried P3s from X's review` item."""
    r, _ = review("mml-m7-fnname8fix-r1-review", "mml-m7-fnname8fix-r1", "changes", NOW - 2 * H)
    nxt = dict(task("mml-m7-harden3-r1", state="queued"), created=NOW - H, brief="/b/harden3.md")
    old = dict(task("mml-m7-old-r1", state="done"), created=NOW - 3 * H, brief="/b/old.md")
    item = "**Also first (carried P3s from fnname8fix's review, `/x/m7-fnname8fix-r1-review.md`, own commit):** fix them."
    assert fr.carried_reviews([r, nxt], None, {"/b/harden3.md": item}) == {r["id"]}
    assert fr.carried_reviews([r, old], None, {"/b/old.md": item}) == set()                    # a brief before the review
    sib = item.replace("fnname8fix's", "fnname8fix2's")
    assert fr.carried_reviews([r, nxt], None, {"/b/harden3.md": sib}) == set()                 # another task's review


def test_harden3_row2_alerts_skip_carried_reviews():
    """Row 2: lane_changes_in_a_row and changes_rate_last10 skip a carried CHANGES review; review_changes_unhandled treats it
    as handled."""
    ts = chain(["changes", "changes", "changes"])
    assert "lane_changes_in_a_row" in keys(run(data(tasks=ts))[1])
    f, a = run(data(tasks=ts, carried_reviews={"c2-rev"}))
    assert f["lanes"]["laneA"]["changes_in_a_row"] == 2 and "lane_changes_in_a_row" not in keys(a)
    rs = rate_tasks(9, n=11)                                      # last 10: r1..r10, 8 changes
    assert "changes_rate_last10" in keys(run(data(tasks=rs))[1])
    f, a = run(data(tasks=rs, carried_reviews={"r3", "r4", "r5"}))  # 8 reviews left, fewer than 10
    assert "changes_rate_last10" not in keys(a) and f["reviews"]["carried_skipped"] == 3
    r, _ = review("r", "code", "changes", NOW - H)
    assert fr.unhandled_reviews([r], [], NOW, TH["review_changes_unhandled"], TH["review_changes_max_age_hours"]) == [r]
    assert fr.unhandled_reviews([r], [], NOW, TH["review_changes_unhandled"], TH["review_changes_max_age_hours"],
                                carried={"r"}) == []


def test_harden3_row2_collect_reads_the_table_and_briefs(tmp_path, monkeypatch):
    """Row 2: collect() reads `<orch>/carried-findings.md` and the briefs of tasks created after a CHANGES review."""
    r, _ = review("mml-m7-harden2-r1-review", "mml-m7-harden2-r1", "changes", NOW - 2 * H)
    (tmp_path / "carried-findings.md").write_text(CARRIED_HEAD + carried_row(NOW - H, "harden2 review"))
    got = fr.read_carried(tmp_path, [r])
    assert got == {r["id"]}


# ---- m7-harden4 row 3 (harden3 review P2 #5): a carry note names one review, not every attempt's ------------------------------
def test_harden4_row3_a_carry_note_picks_only_its_review():
    """Harden3 review P2 #5: a brief linking `m7-example-r2-review.md` marked every older CHANGES review of `example` carried, so
    r1's separate review was hidden from all three alerts. The linked report decides; an explicit attempt picks that attempt's
    latest; a bare name picks the latest eligible CHANGES verdict before the brief was created."""
    r1, _ = review("mml-m7-example-r1-review", "mml-m7-example-r1", "changes", NOW - 3 * H)
    r2, _ = review("mml-m7-example-r2-review", "mml-m7-example-r2", "changes", NOW - 2 * H)
    late, _ = review("mml-m7-example-r3-review", "mml-m7-example-r3", "changes", NOW - 0.5 * H)   # after the brief
    nxt = dict(task("mml-m7-harden9-r1", state="queued"), created=NOW - H, brief="/b/n.md")
    tasks = [r1, r2, late, nxt]

    def carried(item):
        return fr.carried_reviews(tasks, None, {"/b/n.md": item})
    link = "**Also first (carried P3s from example's review, `/x/.team/m7-example-r2-review.md`, own commit):** fix them."
    assert carried(link) == {r2["id"]}
    assert carried(link.replace("r2-review.md", "r1-review.md")) == {r1["id"]}
    assert carried(link.replace("r2-review.md", "r9-review.md")) == set()            # a link to no known review: none
    assert carried("**Also first (carried P3s from example-r1's review, own commit):** x") == {r1["id"]}
    assert carried("**Also first (carried P3 from m7-example r1's review):** x") == {r1["id"]}
    assert carried("**Also first (carried P3s from example's review, own commit):** x") == {r2["id"]}


# ---- m7-harden4fix r1 (harden4 review P2 #2): one carry note carries at most one review ---------------------------------------
def test_harden4fix_a_note_citing_two_attempts_carries_at_most_one():
    """Harden4 review P2 #2: an explicit r2 carry linking r2's report and then r1's report (a comparison) marked both carried.
    The explicit attempt picks the agreeing link only; a link that disagrees with it carries nothing; a note without an
    attempt that links two attempts' reports is ambiguous and carries nothing (both stay alerts)."""
    r1, _ = review("mml-m7-example-r1-review", "mml-m7-example-r1", "changes", NOW - 3 * H)
    r2, _ = review("mml-m7-example-r2-review", "mml-m7-example-r2", "changes", NOW - 2 * H)
    nxt = dict(task("mml-m7-harden9-r1", state="queued"), created=NOW - H, brief="/b/n.md")
    tasks = [r1, r2, nxt]

    def carried(item):
        return fr.carried_reviews(tasks, None, {"/b/n.md": item})
    two = ("**Also first (carried P3s from example r2's review, `/x/m7-example-r2-review.md`, compare"
           " `/x/m7-example-r1-review.md`):** fix them.")
    assert carried(two) == {r2["id"]}
    assert carried(two.replace("example r2's", "example-r1's")) == {r1["id"]}
    assert carried("**Also first (carried P3s from example r2's review, `/x/m7-example-r1-review.md`):** x") == set()
    assert carried(two.replace("example r2's", "example's")) == set()                          # ambiguous: none
    assert fr.carried_reviews(tasks, None, {"/b/n.md": two, "/b/m.md": two.replace("example r2's", "example's")}) == {r2["id"]}


# ---- m7-lane4harden1 item 4: disabled panes in config/servbot.yaml do not count as lanes --------------------------------------
def test_harden1_item4_servbot_panes_skips_disabled(tmp_path):
    """Panes with `enabled: false` are skipped (so they never count as lanes); panes without `enabled` or with
    `enabled: true` stay enabled."""
    cfg = tmp_path / "config"
    cfg.mkdir()
    (cfg / "servbot.yaml").write_text(
        "panes:\n"
        "  mml-coder:\n"
        "    {lane: lane1, branch: farmhits}\n"
        "  mml-coder2:\n"
        "    {lane: decomp, branch: decomp, enabled: true}\n"
        "  mml-coder4:\n"
        "    {lane: lane4, branch: lane4, enabled: false}\n"
        "  mml-reviewer:\n"
        "    {enabled: true}\n"
    )
    lanes = fr._servbot_panes(tmp_path)
    assert lanes == {"lane1": "farmhits", "decomp": "decomp"}, lanes
    # Control: compute() with those lanes raises no alert for disabled lane4
    tasks = [
        task("t1", lane="lane1", state="done", finished=NOW - 5 * M),
        task("t2", lane="decomp", state="done", finished=NOW - 5 * M),
        task("t4", lane="lane4", state="done", finished=NOW - 5 * H),
    ]
    _, alerts = run(data(lanes=lanes, tasks=tasks))
    assert not any(subj == "lane4" for k, subj, _ in alerts), alerts


# ---- m7-teamdocs1: the idle alert follows coders, not lanes (one shared queue, user 2026-11-26) -------------------------------------
def coder_task(id, model="opus", lane=None, state="queued", created=NOW - H, **kw):
    t = dict(task(id, lane=lane, state=state), model=model, created=created, deps=[], ready_at=None)
    t.update(kw)
    return t


CODERS = [{"pane": "mml-coder2", "model": "opus", "lane": "decomp", "kind": "claude", "worktrees": ["/home/u/MML1-decomp"], "never": "orchestrator"},
          {"pane": "mml-coder3", "model": "sol", "lane": "lane3", "kind": "codex", "worktrees": ["/home/u/MML1-lane3"], "never": "orchestrator"}]


@pytest.mark.parametrize("minutes,alerts", [(19, False), (20, False), (21, True)])
def test_coder_idle_fires_for_a_free_coder_with_a_ready_task_of_its_model(minutes, alerts):
    d = data(coders=CODERS, tasks=[coder_task("q1", created=NOW - minutes * M)])
    f, a = run_idle(d)
    assert [(k, s) for k, s, _ in a] == ([("coder_idle_minutes", "mml-coder2")] if alerts else [])
    assert [c["pane"] for c in f["free_coders"]] == ["mml-coder2"]
    if alerts:
        assert a[0][2] == f"free for {minutes}m while 1 ready opus task(s) wait, first q1 (limit 20m)"


def test_coder_idle_needs_its_model_and_an_unbound_or_own_lane_task():
    old = NOW - 5 * H
    other_model = coder_task("s1", model="neon", created=old)
    other_lane = coder_task("l6", lane="lane6", created=old)
    own_lane = coder_task("d1", lane="decomp", created=old)
    assert not run_idle(data(coders=CODERS, tasks=[other_model, other_lane]))[1]
    assert [s for _, s, _ in run_idle(data(coders=CODERS, tasks=[own_lane]))[1]] == ["mml-coder2"]
    sol = coder_task("x", model="sol", created=old)
    assert [s for _, s, _ in run_idle(data(coders=CODERS, tasks=[sol]))[1]] == ["mml-coder3"]


def test_coder_idle_not_while_the_pane_runs_a_task_nor_for_blocked_reviews_or_parked():
    old = NOW - 5 * H
    busy = dict(coder_task("r", state="running", started=old), pane="mml-coder2")
    assert not run_idle(data(coders=CODERS, tasks=[busy, coder_task("q", created=old)]))[1]
    dep_open = coder_task("q2", created=old, deps=["r"])
    free = dict(busy, state="done", finished=NOW - 5 * M)
    assert not run_idle(data(coders=CODERS, tasks=[dict(busy, pane="other"), dep_open]))[1]  # its dependency is not done yet
    assert not run_idle(data(coders=CODERS, tasks=[coder_task("rv", role="review", created=old)]))[1]  # reviews are not coder work
    assert not run_idle(data(coders=CODERS, tasks=[coder_task("pk", state="parked", created=old)]))[1]
    assert not run_idle(data(coders=CODERS, tasks=[coder_task("m", created=old, deps=["missing"])]))[1]
    # the pane finished 5 minutes ago: free for 5 minutes, whatever the task's age
    f, a = run_idle(data(coders=CODERS, tasks=[free, coder_task("q", created=old)]))
    assert not a and f["free_coders"][0]["idle"] == 5 * M


# ---- m7-orchtools1: a resumed parked task is work on the pane (mml-coder2 "free for 2h32m" at 03:3x on 2026-12-17 while it worked the
# resumed st19shape1 and cdshape1; a parked row keeps neither its pane nor a finish time) ------------------------------------------------
def iso_stamp(t):
    return datetime.fromtimestamp(t).astimezone().isoformat(timespec="seconds")


def resumed_log(tmp_path, *lines):
    path = tmp_path / "events.log"
    path.write_text("".join(f"{iso_stamp(t)} {rest}\n" for t, rest in lines))
    return path


def test_pane_work_reads_first_and_resumed_starts_until_the_park_or_finish(tmp_path):
    path = resumed_log(
        tmp_path,
        (NOW - 3 * H, "task-start queue=mml id=old pane=mml-coder2 lane=decomp"),
        (NOW - 152 * M, "task-done queue=mml id=old"),
        (NOW - 20 * M, "task-start queue=mml id=p1 pane=mml-coder2 lane=decomp resumed"),
        (NOW - 20 * M + 5, "dispatch-sent queue=mml id=p1 pane=mml-coder2 model=opus effort=medium resumed"),
        (NOW - 8 * M, "task-park queue=mml id=p1 jobs=j2 lane=decomp"),
        (NOW - 7 * M, "task-start queue=other id=zz pane=mml-coder2 lane=decomp"),
        (NOW - 6 * M, "task-start queue=mml id=p2 pane=mml-coder3 lane=lane3 resumed"),
        (NOW - 5 * M, "task-park queue=mml id=p1 jobs=j3 lane=decomp"),           # not on a pane any more: changes nothing
    )
    w = fr.pane_work(path, "mml")
    assert w == {"mml-coder2": {"task": "p1", "since": NOW - 20 * M, "until": NOW - 8 * M},
                 "mml-coder3": {"task": "p2", "since": NOW - 6 * M, "until": None}}
    assert fr.pane_work(tmp_path / "missing", "mml") == {}


def test_coder_idle_counts_a_resumed_task_as_work_until_it_parks_or_finishes(tmp_path):
    # the pane's last FINISHED task ended 2h32m ago and a ready task has waited as long; since then the pane worked resumed task p1
    done = dict(coder_task("old", state="done", started=NOW - 3 * H, finished=NOW - 152 * M), pane="mml-coder2")
    waits = coder_task("q", created=NOW - 152 * M)
    parked = coder_task("p1", lane="decomp", state="parked", started=NOW - 20 * M)       # parked again: no pane, no finish time
    start = (NOW - 20 * M, "task-start queue=mml id=p1 pane=mml-coder2 lane=decomp resumed")
    # before: the rows alone say free for 2h32m
    f, a = run_idle(data(coders=CODERS, tasks=[done, waits, parked]))
    assert keys(a) == ["coder_idle_minutes"] and "free for 2h32m" in a[0][2]
    # parked again 8 minutes ago: free for 8 minutes, no alert
    log = resumed_log(tmp_path, start, (NOW - 8 * M, "task-park queue=mml id=p1 jobs=j2 lane=decomp"))
    f, a = run_idle(data(coders=CODERS, tasks=[done, waits, parked], pane_work=fr.pane_work(log, "mml")))
    assert not a and f["free_coders"][0]["idle"] == 8 * M
    # the same once it has been free past the limit: the alert counts from the park
    log = resumed_log(tmp_path, (NOW - 50 * M, start[1]), (NOW - 25 * M, "task-park queue=mml id=p1 jobs=j2 lane=decomp"))
    f, a = run_idle(data(coders=CODERS, tasks=[done, waits, parked], pane_work=fr.pane_work(log, "mml")))
    assert keys(a) == ["coder_idle_minutes"] and "free for 25m" in a[0][2]
    # still working the resumed task (the row runs, whatever pane it names): busy, not listed
    log = resumed_log(tmp_path, start)
    running = dict(parked, state="running", pane=None)
    f, a = run_idle(data(coders=CODERS, tasks=[done, waits, running], pane_work=fr.pane_work(log, "mml")))
    assert not a and f["free_coders"] == []
    # a stale open stay (the log never saw the task leave, the row is done): the pane is not hidden
    gone = dict(parked, state="done", finished=NOW - 152 * M)
    f, a = run_idle(data(coders=CODERS, tasks=[done, waits, gone], pane_work=fr.pane_work(log, "mml")))
    assert keys(a) == ["coder_idle_minutes"] and "free for 2h32m" in a[0][2]


def test_coder_idle_counts_from_ready_at_and_the_last_dependency():
    done = dict(coder_task("dep", state="done", started=NOW - 9 * H, finished=NOW - 10 * M), pane="elsewhere")
    waited = coder_task("q", created=NOW - 9 * H, deps=["dep"])
    f, a = run_idle(data(coders=CODERS, tasks=[done, waited]))
    assert not a and f["free_coders"][0]["idle"] == 10 * M
    woken = coder_task("w", state="ready", created=NOW - 9 * H, ready_at=NOW - 30 * M)
    f, a = run_idle(data(coders=CODERS, tasks=[woken]))
    assert keys(a) == ["coder_idle_minutes"] and f["free_coders"][0]["idle"] == 30 * M


def test_coder_idle_renders_and_is_skipped_without_coders():
    d = data(coders=CODERS, tasks=[coder_task("q", created=NOW - H)])
    md = fr.render_md(*run_idle(d), NOW)
    assert "- free coder mml-coder2 (opus): 1 ready task(s), first q, free for 1h00m" in md
    f, a = run_idle(data(tasks=[coder_task("q", created=NOW - H)]))
    assert f["free_coders"] is None and not a
    assert "free coder" not in fr.render_md(f, a, NOW)
    assert "- free coders: none" in fr.render_md(*run_idle(data(coders=CODERS)), NOW)


def test_servbot_coders_reads_enabled_coder_panes(tmp_path):
    (tmp_path / "config").mkdir()
    (tmp_path / "config" / "servbot.yaml").write_text(
        "panes:\n"
        "  mml-coder:\n    {model: sol, lane: lane1, sections: [Coder rules], enabled: false}\n"
        "  mml-coder2:\n    {model: opus, lane: decomp, sections: [Coder rules]}\n"
        "  mml-coder9:\n    {model: neon, sections: [Coder rules]}\n"
        "  mml-reviewer:\n    {model: codex, sections: [Reviewer rules]}\n")
    # no `worktree:` (Servbot refuses the pane): no worktree matches; neon is not in the default models: no agent kind
    coders = [{k: v for k, v in c.items() if k not in ("dispatch_labels", "label_config")}
              for c in fr._servbot_coders(tmp_path)]
    assert coders == [{"pane": "mml-coder2", "model": "opus", "lane": "decomp", "kind": "claude", "worktrees": [],
                                             "never": "orchestrator"},
                                            {"pane": "mml-coder9", "model": "neon", "lane": None, "kind": None, "worktrees": [],
                                             "never": "orchestrator"}]
    (tmp_path / "config" / "servbot.yaml").write_text("panes: [1]\n")
    with pytest.raises(fr.CollectError):
        fr._servbot_coders(tmp_path)


# ---- m7-teamdocs1fix: the idle alert counts only work Servbot could dispatch (its own core.blockers, read-only) ---------------------
SERVBOT_SRC = Path(os.environ.get("SERVBOT_SRC") or Path.home() / "servbot")


@pytest.fixture
def sbq(tmp_path):
    """A fake Servbot queue `mml` in a throwaway database (Servbot's own schema), with helpers to add tasks and read it back."""
    if not (SERVBOT_SRC / "servbot" / "core.py").is_file():
        pytest.skip(f"no Servbot source at {SERVBOT_SRC} (set SERVBOT_SRC)")
    core = fr.servbot_core()
    assert core is not None
    path = tmp_path / "servbot.db"
    store = core.Store(path)
    queue_cfg = tmp_path / "queue.yaml"
    queue_cfg.write_text("git: {}\n", encoding="utf-8")
    store.db.execute("INSERT INTO queues VALUES ('mml', ?, ?)", (str(queue_cfg), NOW - 9 * H))

    class Q:
        db, events = store.db, tmp_path / "events.log"
        servbot = store                                  # the Store itself (m7-retrotool8: Servbot's own transitions)

        def add(self, id, state="queued", model="opus", role="code", claims=(), deps=(), created=NOW - H, **kw):
            row = dict(id=id, queue="mml", model=model, role=role, state=state, brief="b", claims=json.dumps(list(claims)),
                       deps=json.dumps(list(deps)), created=created, **kw)
            store.db.execute(f"INSERT INTO tasks ({','.join(row)}) VALUES ({','.join('?' * len(row))})", list(row.values()))

        def set(self, id, **kw):
            store.db.execute(f"UPDATE tasks SET {','.join(k + '=?' for k in kw)} WHERE id=?", [*kw.values(), id])

        def runnable(self):
            return fr.servbot_runnable(path, "mml", self.events, core, now=NOW)

        def tasks(self):
            return [core.task_dict(r) for r in store.db.execute("SELECT * FROM tasks")]

        def report(self):
            """(free coders, alerts) of compute() over this queue, and whether Servbot's pick_next would give mml-coder2 a task."""
            f, a = run_idle(data(coders=CODERS, tasks=self.tasks(), runnable=self.runnable()))
            return f["free_coders"], a, core.pick_next(store.db, "mml", "opus", "decomp") is not None
    yield Q()
    store.close()


def test_review_ready_servbot_blockers_and_latest_finish(sbq):
    sbq.add("code", state="running", started=NOW - 2 * H)
    sbq.add("review", role="review", deps=["code"], created=NOW - 3 * H)
    path = Path(sbq.db.execute("PRAGMA database_list").fetchone()[2])

    def waiting():
        runnable = fr.servbot_runnable(path, "mml", sbq.events, now=NOW, roles=("code", "review"))
        _, alerts = run(data(tasks=sbq.tasks(), runnable=runnable))
        return runnable, [a for a in alerts if a[0] == "review_ready"]

    assert waiting() == ({}, [])
    sbq.set("code", state="done", finished=NOW - 10 * M)
    assert waiting() == ({"review": NOW - 10 * M}, [])
    sbq.set("code", finished=NOW - 40 * M)
    runnable, alerts = waiting()
    assert runnable == {"review": NOW - 40 * M}
    assert alerts == [("review_ready", "review", "ready 40 min, 0 review pane(s) of its model enabled")]
    # The default remains code-only for existing callers.
    assert sbq.runnable() == {}
    sbq.add("holder", state="running", claims=["tools/"], started=NOW - H)
    sbq.set("review", claims=json.dumps(["tools/flowreport.py"]))
    assert waiting() == ({}, [])


def test_coder_idle_waits_for_a_claim_overlap_and_starts_its_clock_at_the_release(sbq):
    sbq.add("hold", state="running", claims=["tools/flowreport.py"], pane="mml-coder3", started=NOW - 2 * H)
    sbq.add("q", claims=["tools/"], created=NOW - 2 * H)
    free, a, servbot_would = sbq.report()
    assert sbq.runnable() == {} and not servbot_would
    assert free == [] and not a
    # the dependency-only rule of m7-teamdocs1 r1 (the review's probe): mml-coder2 idle 2h with 1 ready task
    assert [(c["pane"], c["idle"]) for c in run_idle(data(coders=CODERS, tasks=sbq.tasks()))[0]["free_coders"]] == [("mml-coder2", 2 * H)]
    sbq.set("hold", state="done", finished=NOW - 5 * M)  # the holder finishes: the task is runnable from then, not from its creation
    free, a, servbot_would = sbq.report()
    assert servbot_would and sbq.runnable() == {"q": NOW - 5 * M}
    assert [(c["pane"], c["idle"]) for c in free] == [("mml-coder2", 5 * M)] and not a
    sbq.set("hold", finished=NOW - 25 * M)
    free, a, _ = sbq.report()
    assert keys(a) == ["coder_idle_minutes"] and free[0]["idle"] == 25 * M


# ---- m7-teamdocs1fix2: the clock starts at the real transition out of a blocking state (Servbot's events), review m7-teamdocs1fix r1 -------
def test_coder_idle_clock_starts_when_a_running_holder_is_released_to_queued(sbq):
    """P2 #1: `servbot release` puts a running holder back to queued without a finish time; the clock starts at its `task-released`."""
    sbq.add("hold", state="running", claims=["tools/flowreport.py"], pane="mml-coder3", started=NOW - 2 * H, created=NOW - 3 * H)
    sbq.add("q", claims=["tools/"], created=NOW - 2 * H)
    sbq.events.write_text(f"{datetime_iso(NOW - 3 * H)} task-add queue=mml id=hold model=opus role=code\n"
                          f"{datetime_iso(NOW - 2 * H)} task-add queue=mml id=q model=opus role=code\n"
                          f"{datetime_iso(NOW - 2 * H)} task-start queue=mml id=hold pane=mml-coder3\n")
    assert sbq.report()[:3] == ([], [], False)
    sbq.set("hold", state="queued", pane=None, note="released from mml-coder3")           # core.cmd_release(): no `finished`
    with sbq.events.open("a") as f:
        f.write(f"{datetime_iso(NOW - M)} task-released queue=mml id=hold pane=mml-coder3\n")
    free, a, servbot_would = sbq.report()
    # `hold` is queued now and no longer blocks; it is runnable itself, counted from its own release, not its creation
    assert servbot_would and sbq.runnable() == {"q": NOW - M, "hold": NOW - M}
    assert [(c["pane"], c["idle"]) for c in free] == [("mml-coder2", M)] and not a        # not the 2 h it waited blocked
    # the threshold passed after the release: the alert fires, counted from the release
    sbq.events.write_text(sbq.events.read_text().replace(datetime_iso(NOW - M), datetime_iso(NOW - 25 * M)))
    free, a, _ = sbq.report()
    assert keys(a) == ["coder_idle_minutes"] and free[0]["idle"] == 25 * M
    # the release not in the log (an unreadable transition): the clock starts late, at now, never at the task's creation
    sbq.events.write_text(f"{datetime_iso(NOW - 2 * H)} task-start queue=mml id=hold pane=mml-coder3\n")
    assert sbq.runnable() == {"q": NOW, "hold": NOW} and not sbq.report()[1]
    sbq.events.unlink()
    assert sbq.runnable() == {"q": NOW, "hold": NOW}


def test_coder_idle_clock_ignores_a_cancelled_task_that_never_held_its_claims(sbq):
    """P2 #2: an overlapping task cancelled (or failed) from queued never blocked the candidate: its existing idle time stands."""
    sbq.add("q", claims=["tools/"], created=NOW - 2 * H)
    sbq.add("other", model="sonnet", claims=["tools/flowreport.py"], created=NOW - 3 * H)
    free, a, servbot_would = sbq.report()
    assert servbot_would and free[0]["idle"] == 2 * H and keys(a) == ["coder_idle_minutes"]
    sbq.set("other", state="cancelled", finished=NOW - M)                       # core.cmd_cancel(): `finished` set, `started` stays None
    sbq.events.write_text(f"{datetime_iso(NOW - 3 * H)} task-add queue=mml id=other model=sonnet role=code\n"
                          f"{datetime_iso(NOW - M)} task-cancelled queue=mml id=other\n")
    free, a, servbot_would = sbq.report()
    assert servbot_would and sbq.runnable() == {"q": NOW - 2 * H}
    assert free[0]["idle"] == 2 * H and keys(a) == ["coder_idle_minutes"]
    sbq.events.unlink()                                                          # no log: `started` None says it never held them
    assert sbq.runnable() == {"q": NOW - 2 * H}
    sbq.set("other", state="failed")
    assert sbq.runnable() == {"q": NOW - 2 * H}


def test_coder_idle_clock_counts_the_release_not_a_later_cancel_from_queued(sbq):
    """A holder released (50 min ago), then cancelled from queued (1 min ago): only the release unblocked the candidate."""
    sbq.add("q", claims=["tools/"], created=NOW - 2 * H)
    sbq.add("other", state="cancelled", claims=["tools/flowreport.py"], created=NOW - 3 * H, started=NOW - 2 * H, finished=NOW - M)
    sbq.events.write_text(f"{datetime_iso(NOW - 2 * H)} task-start queue=mml id=other pane=mml-coder3\n"
                          f"{datetime_iso(NOW - 50 * M)} task-released queue=mml id=other pane=mml-coder3\n"
                          f"{datetime_iso(NOW - M)} task-cancelled queue=mml id=other\n")
    assert sbq.runnable() == {"q": NOW - 50 * M}
    # parked, woken (ready) and then cancelled: it held its claims until the cancel
    sbq.events.write_text(f"{datetime_iso(NOW - 2 * H)} task-start queue=mml id=other pane=mml-coder3\n"
                          f"{datetime_iso(NOW - 90 * M)} task-park queue=mml id=other jobs=j1\n"
                          f"{datetime_iso(NOW - 60 * M)} task-ready queue=mml id=other model=opus job=j1\n"
                          f"{datetime_iso(NOW - M)} task-cancelled queue=mml id=other\n")
    assert sbq.runnable() == {"q": NOW - M}
    # another queue's events for the same id are not this queue's
    sbq.events.write_text(f"{datetime_iso(NOW - 2 * H)} task-start queue=mml id=other pane=mml-coder3\n"
                          f"{datetime_iso(NOW - 50 * M)} task-released queue=mml id=other pane=mml-coder3\n"
                          f"{datetime_iso(NOW - 10 * M)} task-start queue=else id=other pane=x\n"
                          f"{datetime_iso(NOW - M)} task-cancelled queue=else id=other\n")
    assert sbq.runnable() == {"q": NOW - 50 * M}


# ---- m7-teamdocs1fix3: only the latest attempt's transitions count (review m7-teamdocs1fix2 r1 P2) ----------------------------------------
def test_coder_idle_clock_ignores_an_earlier_attempts_exit_when_the_latest_is_missing(sbq):
    """The review's probe: first attempt done, retried, started again, the second release not in the log. Neither the overlapping candidate
    nor the released task itself may count from the first attempt's done or retry: both fall back to now (no alert yet)."""
    sbq.add("q", claims=["tools/"], created=NOW - 3 * H)
    sbq.add("hold", claims=["tools/flowreport.py"], created=NOW - 3 * H, started=NOW - 2 * H)
    first = (f"{datetime_iso(NOW - 2 * H)} task-start queue=mml id=hold pane=mml-coder3\n"
             f"{datetime_iso(NOW - 100 * M)} task-done queue=mml id=hold\n"
             f"{datetime_iso(NOW - 98 * M)} task-retry queue=mml id=hold\n")
    second = f"{datetime_iso(NOW - H)} task-start queue=mml id=hold pane=mml-coder3\n"
    for started in (NOW - 2 * H, NOW - H):         # the row's `started` of the first attempt (the probe) or of the second
        sbq.set("hold", started=started)
        sbq.events.write_text(first + second)
        assert sbq.runnable() == {"q": NOW, "hold": NOW}
        free, a, servbot_would = sbq.report()
        assert servbot_would and free[0]["idle"] == 0 and not a
        # the second release in the log: both clocks start there
        sbq.events.write_text(first + second + f"{datetime_iso(NOW - 25 * M)} task-released queue=mml id=hold pane=mml-coder3\n")
        assert sbq.runnable() == {"q": NOW - 25 * M, "hold": NOW - 25 * M}
        assert keys(sbq.report()[1]) == ["coder_idle_minutes"]
    # the second start itself not in the log (the row says it): the first attempt's events are older than it and do not count
    sbq.events.write_text(first)
    assert sbq.runnable() == {"q": NOW, "hold": NOW}
    # ... nor a retry logged in the second of that unlogged start, ahead of it
    sbq.events.write_text(first + f"{datetime_iso(NOW - H)} task-retry queue=mml id=hold\n")
    assert sbq.runnable() == {"q": NOW, "hold": NOW}
    # finished (failed) in the second attempt, the exit not in the log: counted from `finished`, never from the first attempt's done
    sbq.set("hold", state="failed", finished=NOW - 30 * M)
    sbq.events.write_text(first + second)
    assert sbq.runnable() == {"q": NOW - 30 * M}
    # a `finished` older than the latest start is the earlier attempt's: now
    sbq.set("hold", finished=NOW - 100 * M)
    assert sbq.runnable() == {"q": NOW}


def test_coder_idle_waits_for_a_changes_review_dependency_and_its_release(sbq):
    sbq.add("work", state="done", finished=NOW - 3 * H, created=NOW - 4 * H)
    sbq.add("work-review", state="done", role="review", model="codex", of="work", finished=NOW - 2 * H,
            note="findings\nVERDICT: CHANGES REQUESTED\nREVIEW: DONE")
    sbq.add("next", deps=["work-review"], created=NOW - 4 * H)
    free, a, servbot_would = sbq.report()
    assert sbq.runnable() == {} and not servbot_would and free == [] and not a
    # the orchestrator points the follow-up at the fix round's review (`servbot after`), which approves 10 minutes ago
    sbq.add("fix-review", state="done", role="review", model="codex", finished=NOW - 10 * M, note="VERDICT: APPROVE\nREVIEW: DONE")
    sbq.set("next", deps=json.dumps(["fix-review"]))
    free, a, servbot_would = sbq.report()
    assert servbot_would and sbq.runnable() == {"next": NOW - 10 * M} and free[0]["idle"] == 10 * M and not a
    # dropped with no new dependency: the clock starts at the `servbot after` (events log), not at the task's creation
    sbq.set("next", deps="[]")
    sbq.events.write_text("2026-01-15T00:00:00+00:00 task-add queue=mml id=next model=opus\n"
                          f"{datetime_iso(NOW - 30 * M)} task-after queue=mml id=next deps=\n")
    free, a, _ = sbq.report()
    assert sbq.runnable() == {"next": NOW - 30 * M} and keys(a) == ["coder_idle_minutes"] and free[0]["idle"] == 30 * M


def test_coder_idle_waits_for_a_pre_review_hold(sbq):
    # A stacked same-lane follow-up clears code_dependency_hold once work's pre-review passes; an unbound one stays held.
    sbq.add("work", state="done", finished=NOW - 3 * H, lane="decomp")
    sbq.add("next", deps=["work"], created=NOW - 4 * H, lane="decomp")
    sbq.add("unbound", deps=["work"], created=NOW - 4 * H)
    sbq.db.execute("INSERT INTO prereview (task, state, updated) VALUES ('work', 'pending', ?)", (NOW - 3 * H,))
    assert sbq.report()[:3] == ([], [], False)
    sbq.db.execute("UPDATE prereview SET state='passed', updated=? WHERE task='work'", (NOW - 7 * M,))
    free, a, servbot_would = sbq.report()
    assert servbot_would and free[0]["idle"] == 7 * M and not a
    assert sbq.runnable() == {"next": NOW - 7 * M}


def test_coder_idle_agrees_with_pick_next_and_skips_when_servbot_is_unreadable(sbq, tmp_path):
    sbq.add("a", created=NOW - 3 * H)
    free, a, servbot_would = sbq.report()
    assert servbot_would and free[0]["first"] == "a" and keys(a) == ["coder_idle_minutes"]
    assert fr.servbot_runnable(tmp_path / "missing.db", "mml") is None
    f, a = run_idle(data(coders=CODERS, tasks=sbq.tasks(), runnable=None))
    assert f["free_coders"] is None and f["free_coders_unread"] and not a
    assert "- free coders: Servbot's blockers unreadable (its module or database), check skipped" in fr.render_md(f, a, NOW)


def test_servbot_runnable_opens_the_database_read_only(sbq, tmp_path, monkeypatch):
    sbq.add("a")
    seen, connect = [], sqlite3.connect
    monkeypatch.setattr(fr.sqlite3, "connect", lambda path, **kw: seen.append((path, kw.get("uri"))) or connect(path, **kw))
    assert sbq.runnable() == {"a": NOW - H}
    assert seen == [(f"file:{(tmp_path / 'servbot.db').resolve()}?mode=ro", True)]


def datetime_iso(ts):
    from datetime import datetime, timezone
    return datetime.fromtimestamp(ts, timezone.utc).isoformat(timespec="seconds")


# --- m7-demtrip1: held tips and the progress drop --------------------------------------------------------------------------------

def test_m7_demtrip1_a_held_tip_is_shown_and_alerted_with_its_reason():
    why = "CHECK FAILED (demotions no brief names: st05:func_80112345) in laneA (nothing merged; tools/demotecheck.py; see x)"
    tips = [{"id": "t9", "lane": "laneA", "rev": "a" * 40, "state": "open", "status": "ready"},
            {"id": "t8", "lane": "laneA", "rev": "c" * 40, "state": "open", "status": "ready"}]
    held = [{"id": "t9", "rev": "a" * 40, "lane": "laneA", "why": why, "since": NOW - H},
            {"id": "t8", "rev": "b" * 40, "lane": "laneA", "why": "CHECK FAILED (x)", "since": NOW - H}]   # t8 moved on: not held
    f, a = run_idle(data(tips=tips, held_tips=held))
    assert [h["id"] for h in f["held_tips"]] == ["t9"]
    assert [(k, s) for k, s, _ in a if k == "tip_held"] == [("tip_held", "t9")]
    assert "st05:func_80112345" in [x for k, _, x in a if k == "tip_held"][0]
    md = fr.render_md(f, a, NOW)
    assert "tip t9 (laneA aaaaaaaaaa) HELD by automerge" in md and "st05:func_80112345" in md


def test_m7_demtrip1_a_progress_drop_alerts_a_rise_does_not():
    rows = [{"date": "2026-11-25", "commit": "0bb86d0861+dirty", "done": 9490}, {"date": "2026-11-26", "commit": "e4cb79a3b4+dirty", "done": 9453}]
    f, a = run_idle(data(progress=rows))
    assert ("progress_done_drop", "e4cb79a3b4+dirty") in [(k, s) for k, s, _ in a]
    assert f["progress"]["change"] == -37 and "9490 -> 9453 (-37" in fr.render_md(f, a, NOW)
    f, a = run_idle(data(progress=rows[::-1]))
    assert "progress_done_drop" not in keys(a) and f["progress"]["change"] == 37
    f, a = run_idle(data(progress=rows), progress_done_drop=40)
    assert "progress_done_drop" not in keys(a)
    f, a = run_idle(data(progress=rows[:1]))
    assert f["progress"] is None and "progress_done_drop" not in keys(a)


def test_m7_demtrip1_collect_reads_holds_and_master_progress(tmp_path, monkeypatch):
    repo, orch = tmp_path / "repo", tmp_path / "orch"
    (repo / "config").mkdir(parents=True)
    (repo / "config" / "servbot.yaml").write_text("panes:\n  a: {lane: laneA, branch: brA}\n")
    orch.mkdir()
    (orch / "checkfailed.json").write_text(json.dumps({"t9": {"rev": "a" * 40, "said": True, "lane": "laneA", "why": "CHECK FAILED (y)",
                                                               "since": 5.0}, "t7": {"rev": "d" * 40, "said": False}}))
    csv_text = ("date,commit,total_funcs_asm,total_funcs_functional,total_funcs_matching,total_funcs_fakematch\n"
                "2026-11-24,aaa,0,1,9000,0\n2026-11-25,bbb,0,1,9400,90\n2026-11-26,ccc,0,1,9380,43\n")

    def fake_run(cmd, cwd=None, **kw):
        if cmd[:3] == ["git", "-C", str(repo)] and cmd[3:] == ["show", "master:docs/progress.csv"]:
            return 0, csv_text, ""
        return 0, "[]" if "servbot" in cmd[0] else "", ""
    monkeypatch.setattr(fr, "_run", fake_run)
    d = fr.collect({"repo": str(repo), "orch_dir": str(orch), "queue": "q", "window_hours": 24}, NOW, {"branches": {}})
    assert d["held_tips"] == [{"id": "t7", "rev": "d" * 40, "lane": None, "why": None, "since": None},
                              {"id": "t9", "rev": "a" * 40, "lane": "laneA", "why": "CHECK FAILED (y)", "since": 5.0}]
    assert [r["done"] for r in d["progress"]] == [9490, 9423]


# ---- m7-flowalert1: the empty-queue alert, its early warning, the orchestrator's context size, the 30-minute repeat --------------------
def starved(a):
    return [(k, s) for k, s, _ in a if k == "coder_starved_minutes"]


def done_on(pane, finished, model="opus", id="d"):
    return dict(coder_task(id, model=model, state="done", started=finished - H, finished=finished), pane=pane)


@pytest.mark.parametrize("label", ["gpt-6.2-astra", "ASTRA", "StArLiGhT"])
def test_starvation_disposition_resolves_model_and_configured_alias(label):
    cfg = fr.label_config({"models": {"gpt-6.2-astra": {"agent": "codex"},
                                      "starlight": {"model": "gpt-6.2-astra"}}})
    coder = dict(CODERS[1], model="gpt-6.2-astra", label_config=cfg)
    rows = [(NOW - 2 * H, "Astra older disposition"), (NOW - H, f"{label} dry; namepass15 waits on GB-Q1"),
            (NOW - M, "Opus dry; different dependency")]
    _, alerts = run(data(coders=[coder], dispositions=rows))
    text = next(t for k, _, t in alerts if k == "coder_starved_minutes")
    assert text.endswith(f"disposition {time.strftime('%H:%M', time.localtime(NOW - H))}: {label} dry; namepass15 waits on GB-Q1")


@pytest.mark.parametrize("rows", [[], [(NOW - H, "Astra dry")], [(NOW - 6 * H - 1, "Opus old")],
                                  [(NOW + 1, "Opus future")], [(NOW - H, "myopus dry")], [(NOW - H, "Opuslike dry")],
                                  [(NOW - H, "opus.5 dry")]])
def test_starvation_disposition_absent_stale_other_model_or_partial_word(rows):
    _, alerts = run(data(coders=CODERS[:1], dispositions=rows))
    text = next(t for k, _, t in alerts if k == "coder_starved_minutes")
    assert text.endswith(f"no disposition logged since {time.strftime('%H:%M', time.localtime(NOW - 6 * H))}")


@pytest.mark.parametrize("model,text", [("claude-opus-5-5", "Opus dry."),
                                        ("claude-opus-5-5", "waits for Opus."),
                                        ("gpt-6.2-astra", "No ready work for Astra.")])
def test_starvation_disposition_model_at_sentence_end(model, text):
    coder = dict(CODERS[0], model=model)
    assert fr.starvation_disposition(coder, [(NOW - M, text)], NOW, 6).endswith(": " + text)


@pytest.mark.parametrize("pane,shown", [("mml-coder4", True), ("MML-CODER4.", True),
                                      ("mml-coder40", False), ("mml-coder3", False),
                                      ("other-mml-coder4", False)])
def test_starvation_disposition_matches_own_pane_only(pane, shown):
    coder = dict(CODERS[0], pane="mml-coder4")
    text = f"coder_starved_minutes {pane}: expected, backlog dry"
    result = fr.starvation_disposition(coder, [(NOW - M, text)], NOW, 6)
    assert result.startswith("disposition ") == shown
    if shown:
        assert result.endswith(": " + text)


@pytest.mark.parametrize("length", [159, 160, 161, 300])
def test_starvation_disposition_caps_normalized_text(length):
    coder = dict(CODERS[0], pane="mml-coder4")
    # Match the pane after the retained prefix, so truncation cannot prevent selection.
    text = "x" * (length - len(" mml-coder4")) + " mml-coder4"
    raw = " \n" + text.replace(" ", "\t\n") + "  "
    result = fr.starvation_disposition(coder, [(NOW - M, raw)], NOW, 6)
    prefix = f"disposition {time.strftime('%H:%M', time.localtime(NOW - M))}: "
    assert result == prefix + text[:160] + ("…" if length > 160 else "")


def test_starvation_disposition_text_does_not_change_alert_identity_or_repeat():
    key = ("coder_starved_minutes", "mml-coder4")
    coder = dict(CODERS[0], pane=key[1])
    for text in ["waits for Opus.", "mml-coder4 dry", "Opus " + "x" * 300]:
        suffix = fr.starvation_disposition(coder, [(NOW - M, text)], NOW, 6)
        alerts = [(*key, suffix)]
        assert fr.new_alerts(alerts, {}, NOW, 6) == (alerts, {key: "new"})
        assert fr.new_alerts(alerts, {key: NOW}, NOW + M, 6) == ([], {key: "hold"})
        assert fr.new_alerts(alerts, {key: NOW}, NOW + 121 * M, 6) == (alerts, {key: "repeat"})


def test_starvation_disposition_window_alias_pane_and_equal_time_order():
    cfg = fr.label_config({"models": {"claude-opus-5-5": {"agent": "claude"}, "night": {"model": "claude-opus-5-5"}}})
    coder = dict(CODERS[0], model="night", label_config=cfg)
    rows = [(NOW - H, "Opus dry"), (NOW - H, "claude-opus-5-5 dry; GB-Q2")]
    assert fr.starvation_disposition(coder, rows, NOW, 1).endswith("claude-opus-5-5 dry; GB-Q2")
    assert "no disposition logged" in fr.starvation_disposition(coder, rows, NOW, .5)


def test_recent_dispositions_reads_only_alert_rows_without_writing(tmp_path):
    db = tmp_path / "flow.db"
    assert fr.recent_dispositions(db, NOW, 6) == [] and not db.exists()
    store = fr.flowstore.FlowStore.open_rw(db)
    with store.transaction():
        store.ensure_schema()
        store.add_retro_row(NOW - H, "2026-11-30", "alert", None, "", "", "", "Astra dry")
        store.add_retro_row(NOW - M, "2026-11-30", "note", None, "", "", "", "Astra note")
        store.add_retro_row(NOW - 7 * H, "2026-11-30", "alert", None, "", "", "", "Astra old")
        store.add_retro_row(NOW + M, "2026-11-30", "alert", None, "", "", "", "Astra future")
    store.close()
    before = db.read_bytes()
    assert fr.recent_dispositions(db, NOW, 6) == [(NOW - H, "Astra dry")]
    assert db.read_bytes() == before


def test_starvation_disposition_dry_run_reads_database_and_preserves_it(env, capsys):
    db = env["orch"] / "flow.db"
    store = fr.flowstore.FlowStore.open_rw(db)
    with store.transaction():
        store.ensure_schema()
        store.add_retro_row(NOW - M, "2026-11-30", "alert", None, "", "", "", "Opus dry; waits on GB-Q1")
    store.close()
    env["state"]["data"] = data(coders=CODERS[:1])
    before = db.read_bytes()
    assert fr.main(env["argv"] + ["--dry-run"]) == 1
    out = capsys.readouterr().out
    assert f"disposition {time.strftime('%H:%M', time.localtime(NOW - M))}: Opus dry; waits on GB-Q1" in out
    assert "dry run, nothing written or sent" in out
    assert db.read_bytes() == before and not env["calls"]


@pytest.mark.parametrize("minutes,alerts", [(9, False), (10, False), (11, True)])
def test_starved_fires_for_a_free_coder_with_nothing_queued_for_its_model(minutes, alerts):
    tasks = [done_on("mml-coder2", NOW - minutes * M), done_on("mml-coder3", NOW - M, model="sol", id="s")]
    f, a = run(data(coders=CODERS, tasks=tasks))
    assert starved(a) == ([("coder_starved_minutes", "mml-coder2")] if alerts else [])
    assert [(c["pane"], c["idle"]) for c in f["starved_coders"]] == [("mml-coder2", minutes * M), ("mml-coder3", M)]
    if alerts:
        text = next(t for k, _, t in a if k == "coder_starved_minutes")
        assert text == (f"opus coder free for {minutes}m and no ready opus task is queued for it (limit 10m): queue from .team/orch/backlog.md; "
                        f"MJS: unread; no disposition logged since {time.strftime('%H:%M', time.localtime(NOW - 6 * H))}")
    assert "- starved coder mml-coder2 (opus): no ready task of its model, free for" in fr.render_md(f, a, NOW)


def test_starved_is_silent_while_a_ready_task_of_its_model_waits_and_for_other_models():
    old = done_on("mml-coder2", NOW - H)
    # a ready opus task: coder_idle_minutes' case, never both
    f, a = run(data(coders=CODERS[:1], tasks=[old, coder_task("q", created=NOW - 2 * H)]))
    assert starved(a) == [] and keys(a) == ["coder_idle_minutes"] and f["starved_coders"] == []
    # a queued task of another model or bound to another lane is no work for it
    f, a = run(data(coders=CODERS[:1], tasks=[old, coder_task("n", model="neon"), coder_task("l", lane="lane6")]))
    assert starved(a) == [("coder_starved_minutes", "mml-coder2")]


def test_starved_is_silent_for_a_disabled_or_running_pane(tmp_path):
    (tmp_path / "config").mkdir()
    (tmp_path / "config" / "servbot.yaml").write_text(
        "panes:\n  mml-coder:\n    {model: opus, lane: lane1, sections: [Coder rules], enabled: false}\n"
        "  mml-coder2:\n    {model: opus, lane: decomp, worktree: task, sections: [Coder rules]}\n")
    coders = fr._servbot_coders(tmp_path)
    tasks = [done_on("mml-coder", NOW - 5 * H, id="x"), done_on("mml-coder2", NOW - 5 * H)]
    assert starved(run(data(coders=coders, tasks=tasks))[1]) == [("coder_starved_minutes", "mml-coder2")]  # control: mml-coder is disabled
    busy = dict(coder_task("r", state="running", started=NOW - 5 * H), pane="mml-coder2")
    assert starved(run(data(coders=coders, tasks=tasks + [busy]))[1]) == []


def test_starved_parked_pane_counts_only_when_servbot_would_dispatch_to_it():
    parked = coder_task("p", lane="decomp", state="parked", started=NOW - 3 * H)
    d = data(coders=CODERS[:1], tasks=[done_on("mml-coder2", NOW - 4 * H, id="old"), parked], parked_at={"p": NOW - 40 * M})
    # Herdr says the agent is still working (writing its park reply): the dispatcher would not send, so no alert
    f, a = run(dict(d, agent_states={"mml-coder2": agent_rec(CODERS[0], status="working")}))
    assert starved(a) == [] and f["starved_coders"] == []
    # its agent is idle: Servbot would dispatch to it; counted from the park, not the older finish
    f, a = run(dict(d, agent_states={"mml-coder2": agent_rec(CODERS[0])}))
    assert starved(a) == [("coder_starved_minutes", "mml-coder2")] and f["starved_coders"][0]["idle"] == 40 * M
    # an agent Herdr does not list is not dispatched to either
    assert starved(run(dict(d, agent_states={}))[1]) == []
    # no park time in the log: the parked task's start
    assert run(dict(d, parked_at={}))[0]["starved_coders"][0]["idle"] == 3 * H


def test_starved_without_any_task_on_record_alerts_and_is_skipped_when_servbot_is_unreadable():
    f, a = run(data(coders=CODERS[:1]))
    assert starved(a) == [("coder_starved_minutes", "mml-coder2")] and f["starved_coders"][0]["idle"] is None
    assert "free with no Servbot task on record" in a[0][2]
    f, a = run(data(coders=CODERS[:1], runnable=None))
    assert f["starved_coders"] is None and starved(a) == []
    f, a = run(data(tasks=[done_on("mml-coder2", NOW - H)]))
    assert f["starved_coders"] is None and starved(a) == []


def herdr_raw(pane, **kw):
    """A raw `herdr agent list` record of a dispatchable claude agent named `name` in ~/MML1-decomp (`agent_states()` reads it)."""
    r = {"name": pane, "pane_id": "w1:p" + pane[-1], "terminal_id": "term_" + pane, "agent": "claude", "terminal_title_stripped": pane,
         "cwd": "/home/u/MML1-decomp", "agent_status": "idle", "interactive_ready": True, "state_change_seq": 4}
    r.update(kw)
    return {k: v for k, v in r.items() if v is not DROP}


DROP = object()  # herdr_raw(..., field=DROP) leaves the field out


def starved_on(raw, coders=CODERS[:1]):
    """compute() for one opus coder that finished an hour ago and has nothing queued, given Herdr's raw agent list `raw` (None: unreadable)."""
    return run(data(coders=coders, tasks=[done_on("mml-coder2", NOW - H)], agent_states=fr.agent_states(raw)))


def test_starved_needs_interactive_ready_true_as_servbot_does():
    # m7-flowalert1fix: the dispatcher sends only to `interactive_ready is True`; idle alone is not free
    assert starved(starved_on([herdr_raw("mml-coder2")])[1]) == [("coder_starved_minutes", "mml-coder2")]  # control
    for ready in (False, DROP, None, "yes", 1):
        f, a = starved_on([herdr_raw("mml-coder2", interactive_ready=ready)])
        assert starved(a) == [] and f["starved_coders"] == [], ready
    assert starved(starved_on([herdr_raw("mml-coder2", agent_status="done")])[1]) == [("coder_starved_minutes", "mml-coder2")]
    for status in ("working", "blocked", DROP, None):
        assert starved(starved_on([herdr_raw("mml-coder2", agent_status=status)])[1]) == [], status


def test_starved_is_skipped_when_herdr_is_unavailable():
    f, a = starved_on(None)
    assert f["starved_coders"] is None and f["starved_herdr_unread"] is True and starved(a) == []
    md = fr.render_md(f, a, NOW)
    assert md.splitlines()[0].endswith("no alerts (coder_starved_minutes skipped: Herdr unavailable)")
    assert "- starved coders: Herdr unavailable (Servbot's dispatchability cannot be told), check skipped" in md
    f, a = starved_on([herdr_raw("mml-coder2")])  # control: Herdr read
    assert f["starved_herdr_unread"] is False and "coder_starved_minutes skipped" not in (md := fr.render_md(f, a, NOW)) \
        and "- starved coders: Herdr unavailable" not in md


@pytest.mark.parametrize("why,raw", [
    ("no pane_id", dict(pane_id=DROP)), ("empty pane_id", dict(pane_id="")), ("empty terminal_id", dict(terminal_id="")),
    ("no agent kind", dict(agent=DROP)), ("no title", dict(terminal_title_stripped=DROP)), ("relative cwd", dict(cwd="MML1-decomp")),
    ("another agent kind", dict(agent="codex")), ("cwd outside the pane's worktrees", dict(cwd="/home/u/MML1-lane6")),
    ("the orchestrator's title", dict(terminal_title_stripped="mml-orchestrator")), ("no terminal id", dict(terminal_id=DROP)),
    ("another name", dict(name="mml-coder3")), ("pane_id with a space", dict(pane_id="bad id")),
    ("terminal_id with a space", dict(terminal_id="bad id")), ("agent_session not an object", dict(agent_session="invalid")),
    ("agent_session value not a string", dict(agent_session={"value": 3}))])
def test_starved_is_silent_for_an_unusable_or_mismatched_agent(why, raw):
    """A record Servbot's parser drops, or one its identity check refuses, is a pane the dispatcher skips: never starved."""
    f, a = starved_on([herdr_raw("mml-coder2", **raw)])
    assert starved(a) == [] and f["starved_coders"] == [], why


def test_starved_first_record_of_a_name_wins_as_in_servbot():
    first_busy = [herdr_raw("mml-coder2", agent_status="working"), herdr_raw("mml-coder2")]
    assert starved(starved_on(first_busy)[1]) == []
    assert starved(starved_on(first_busy[::-1])[1]) == [("coder_starved_minutes", "mml-coder2")]


@pytest.mark.parametrize("bad", [dict(pane_id="bad id"), dict(terminal_id="bad id"), dict(agent_session="invalid"),
                                 dict(agent_session={"value": 3}), dict(pane_id=""), dict(cwd="rel")])
def test_starved_refused_first_record_does_not_shadow_a_usable_one(bad):
    """Servbot drops a record its parser refuses before the first-of-a-name rule: a later usable record of that name is the pane's agent."""
    busy_then_bad = [herdr_raw("mml-coder2", **bad, agent_status="working"), herdr_raw("mml-coder2")]
    assert starved(starved_on(busy_then_bad)[1]) == [("coder_starved_minutes", "mml-coder2")], bad
    bad_then_busy = [herdr_raw("mml-coder2", **bad), herdr_raw("mml-coder2", agent_status="working")]
    assert starved(starved_on(bad_then_busy)[1]) == [], bad
    for herdr in (None, False):  # the mirror and Servbot's own parser (when importable) agree on it
        assert fr.agent_states(busy_then_bad, herdr=herdr)["mml-coder2"]["status"] == "idle", (bad, herdr)


def test_starved_session_controls_still_fire():
    """Control: a well-formed agent_session (an object, value a string or null) is usable, so the alert still fires."""
    for sess in (None, {}, {"value": None}, {"value": "abc-123"}):
        assert starved(starved_on([herdr_raw("mml-coder2", agent_session=sess)])[1]) == [("coder_starved_minutes", "mml-coder2")], sess


def test_starved_dispatchable_parked_pane_fires_from_herdr_raw_records():
    """Control: a pane whose task is parked, its agent idle, ready, of its kind and in its worktree, with nothing queued: Servbot would
    dispatch to it and has nothing to give, so the alert fires, counted from the park."""
    parked = coder_task("p", lane="decomp", state="parked", started=NOW - 3 * H)
    d = data(coders=CODERS[:1], tasks=[done_on("mml-coder2", NOW - 4 * H, id="old"), parked], parked_at={"p": NOW - 40 * M},
             agent_states=fr.agent_states([herdr_raw("mml-coder2")]))
    f, a = run(d)
    assert starved(a) == [("coder_starved_minutes", "mml-coder2")] and f["starved_coders"][0]["idle"] == 40 * M
    # a pane configured `worktree: task` takes any cwd
    assert starved(run(dict(d, coders=[dict(CODERS[0], worktrees=None)], agent_states=fr.agent_states(
        [herdr_raw("mml-coder2", cwd="/elsewhere")])))[1]) == [("coder_starved_minutes", "mml-coder2")]


def test_agent_states_keeps_what_servbots_parser_keeps():
    """agent_states() against Servbot's own `herdr.parse_agent` (read-only import): the same records kept, the same status, terminal
    and readiness."""
    if not (SERVBOT_SRC / "servbot" / "herdr.py").is_file():
        pytest.skip(f"no Servbot source at {SERVBOT_SRC} (set SERVBOT_SRC)")
    assert fr.servbot_core() is not None
    from servbot import herdr as sc
    recs = [herdr_raw("a%d" % i, **kw) for i, kw in enumerate([
        {}, dict(pane_id=DROP), dict(pane_id=""), dict(terminal_id=""), dict(terminal_id=DROP), dict(agent=""), dict(agent=DROP),
        dict(terminal_title_stripped=DROP), dict(terminal_title_stripped=""), dict(cwd="rel"), dict(cwd=""), dict(interactive_ready=False),
        dict(interactive_ready=DROP), dict(interactive_ready="yes"), dict(agent_status=DROP), dict(agent_status=3),
        dict(pane_id="bad id"), dict(pane_id="a\tb"), dict(pane_id=7), dict(terminal_id="bad id"), dict(terminal_id=None),
        dict(agent_session="invalid"), dict(agent_session={"value": 3}), dict(agent_session=[]), dict(agent_session=None),
        dict(agent_session={}), dict(agent_session={"value": None}), dict(agent_session={"value": "s1"}), dict(name=5),
        dict(cwd=3), dict(agent=3), dict(terminal_title_stripped=0)])]
    assert fr.servbot_herdr() is sc
    for ours in (fr.agent_states(recs), fr.agent_states(recs, herdr=None)):  # Servbot's parser, then the mirror
        for r in recs:
            try:
                theirs = sc.parse_agent(r)
            except sc.Unusable:
                assert not isinstance(r.get("name"), str) or r["name"] not in ours, r
                continue
            mine = ours[r["name"]]
            assert (mine["agent"], mine["terminal"], mine["title"], mine["cwd"], mine["status"], mine["ready"]) == \
                (theirs["agent"], theirs["terminal"], theirs["title"], theirs["cwd"], theirs["status"], theirs["ready"]), r


def test_starved_agrees_with_servbot_pick_next_on_a_blocked_queue(sbq):
    """A queued opus task that a claim overlap blocks is no ready work: Servbot gives the pane nothing, so the pane is starved."""
    sbq.add("hold", state="parked", model="sol", claims=["tools/x.py"], started=NOW - 2 * H)
    sbq.add("q", claims=["tools/x.py"])
    sbq.add("d", state="done", started=NOW - 3 * H, finished=NOW - 2 * H, pane="mml-coder2")
    servbot_would = lambda: fr.servbot_core().pick_next(sbq.db, "mml", "opus", "decomp") is not None
    f, a = run(data(coders=CODERS[:1], tasks=sbq.tasks(), runnable=sbq.runnable()))
    assert not servbot_would() and f["free_coders"] == [] and starved(a) == [("coder_starved_minutes", "mml-coder2")]
    sbq.set("hold", state="done", finished=NOW - M)
    f, a = run(data(coders=CODERS[:1], tasks=sbq.tasks(), runnable=sbq.runnable()))
    assert servbot_would() and starved(a) == [] and [c["pane"] for c in f["free_coders"]] == ["mml-coder2"]


def last_task_alerts(a):
    return [(s, t) for k, s, t in a if k == "coder_type_queue_below"]


def test_early_warning_when_every_coder_of_a_model_is_on_a_task_and_nothing_is_queued():
    coders = CODERS + [{"pane": "mml-coder4", "model": "opus", "lane": "lane4", "kind": "claude", "worktrees": None}]
    r2 = dict(coder_task("r2", state="running", started=NOW - H), pane="mml-coder2")
    r4 = dict(coder_task("r4", state="running", started=NOW - H), pane="mml-coder4")
    f, a = run(data(coders=coders, tasks=[r2, r4]))
    assert last_task_alerts(a) == [("opus", "all 2 enabled opus coder(s) are on a task (mml-coder2 r2, mml-coder4 r4) and 0 opus task(s) "
                                    "are queued behind them (limit below 1): queue from .team/orch/backlog.md before one goes idle; parked on live jobs: none")]
    assert f["type_last_tasks"] == {"opus": {"panes": [("mml-coder2", "r2"), ("mml-coder4", "r4")], "queued": 0}}
    assert "- opus: every enabled coder on a task, 0 queued behind them" in fr.render_md(f, a, NOW)
    # one opus coder free: not the early warning (that pane is starved instead)
    assert last_task_alerts(run(data(coders=coders, tasks=[r2]))[1]) == []
    # a ready opus task, or one waiting only on a review still to come, is work behind them
    assert last_task_alerts(run(data(coders=coders, tasks=[r2, r4, coder_task("q")]))[1]) == []
    rv = coder_task("rv", role="review", state="queued")
    assert last_task_alerts(run(data(coders=coders, tasks=[r2, r4, rv, coder_task("f", deps=["rv"])]))[1]) == []
    # waiting on a code task, bound to a lane none of them has, or of another model: not work for them
    for extra in ([coder_task("f", deps=["r2"])], [coder_task("l", lane="lane6")], [coder_task("n", model="sol")]):
        assert [s for s, _ in last_task_alerts(run(data(coders=coders, tasks=[r2, r4, *extra]))[1])] == ["opus"]
    # the threshold: with 2, one queued task still warns; 0 turns it off
    assert [s for s, _ in last_task_alerts(run(data(coders=coders, tasks=[r2, r4, coder_task("q")]), coder_type_queue_below=2)[1])] == ["opus"]
    assert last_task_alerts(run(data(coders=coders, tasks=[r2, r4]), coder_type_queue_below=0)[1]) == []


def test_early_warning_counts_only_what_servbot_would_dispatch():
    r2 = dict(coder_task("r2", state="running", started=NOW - H), pane="mml-coder2")
    blocked = coder_task("q")
    assert [s for s, _ in last_task_alerts(run(data(coders=CODERS[:1], tasks=[r2, blocked], runnable={}))[1])] == ["opus"]
    assert last_task_alerts(run(data(coders=CODERS[:1], tasks=[r2, blocked], runnable={"q": NOW - H}))[1]) == []


def write_log(path, records):
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text("".join(json.dumps(r) + "\n" for r in records))


def usage_rec(inp, read, write, ts="2026-11-27T16:44:00.000Z", side=False, kind="assistant"):
    return {"type": kind, "isSidechain": side, "timestamp": ts,
            "message": {"usage": {"input_tokens": inp, "cache_read_input_tokens": read, "cache_creation_input_tokens": write}}}


def orch_agents(sid="sess-orch", cwd="/home/chris/MML1"):
    return [{"name": "mml-reviewer", "cwd": cwd, "agent_session": {"value": "sess-rev"}},
            {"name": "mml-orchestrator", "cwd": cwd, "agent_session": {"agent": "claude", "value": sid}}]


def test_last_usage_reads_the_newest_main_thread_record_backwards(tmp_path):
    p = tmp_path / "s.jsonl"
    filler = [{"type": "user", "message": {"content": "x" * 500}} for _ in range(400)]
    write_log(p, [usage_rec(1, 10, 100)] + filler + [usage_rec(2, 211264, 500), {"type": "user", "message": {"content": "y"}},
                                                     usage_rec(9, 9, 9, side=True), usage_rec(0, 0, 0)])
    u = fr.last_usage(p, chunk=1000)  # small chunks: records cut by a chunk start are finished by the next one
    assert u == {"tokens": 211766, "at": 1795797840.0}
    assert fr.last_usage(tmp_path / "missing.jsonl") is None
    write_log(p, [{"type": "user", "message": {"content": "fresh"}}])
    assert fr.last_usage(p) is None


def test_orch_context_picks_the_orchestrator_session_not_a_reviewer_in_the_same_folder(tmp_path):
    folder = tmp_path / "-home-chris-MML1"
    write_log(folder / "sess-orch.jsonl", [usage_rec(2, 130000, 1000)])
    write_log(folder / "sess-rev.jsonl", [usage_rec(2, 5000, 0)])
    os.utime(folder / "sess-orch.jsonl", (NOW - H, NOW - H))  # the reviewer's log is the newest file: never picked by age
    ctx = fr.orch_context(orch_agents(), projects=tmp_path)
    assert ctx["tokens"] == 131002 and ctx["path"] == str(folder / "sess-orch.jsonl") and ctx["pane"] == "mml-orchestrator"
    # the session moved to another folder (cwd changed): found by its id
    ctx = fr.orch_context(orch_agents(cwd="/elsewhere"), projects=tmp_path)
    assert ctx["tokens"] == 131002
    assert fr.orch_context(None, projects=tmp_path) is None
    assert fr.orch_context(orch_agents()[:1], projects=tmp_path) is None
    assert fr.orch_context(orch_agents(sid="../x"), projects=tmp_path) is None
    assert fr.orch_context(orch_agents(sid="new"), projects=tmp_path)["tokens"] is None


@pytest.mark.parametrize("tokens,alerts", [(120000, False), (120001, True)])
def test_orch_context_alert_says_to_cycle(tokens, alerts):
    ctx = {"pane": "mml-orchestrator", "session": "s", "path": "p", "tokens": tokens, "at": NOW - 5 * M}
    f, a = run(data(orch_context=ctx))
    got = [(k, s) for k, s, _ in a if k == "orch_context_tokens"]
    assert got == ([("orch_context_tokens", "mml-orchestrator")] if alerts else [])
    if alerts:
        text = next(t for k, _, t in a if k == "orch_context_tokens")
        assert text.startswith(f"context {tokens:,} tokens (last request at ") and "limit 120,000" in text
        assert text.endswith('cycle at the next quiet point: write HANDOFF.md, then tools/session_cycle.py --pane "$HERDR_PANE_ID"')
    assert f"- orchestrator context (mml-orchestrator): {tokens:,} tokens at" in fr.render_md(f, a, NOW)
    assert not [k for k, _, _ in run(data(orch_context=dict(ctx, tokens=None)))[1] if k == "orch_context_tokens"]


@pytest.mark.parametrize("key", ["coder_starved_minutes", "coder_type_queue_below", "orch_context_tokens"])
def test_new_alerts_repeat_every_30_minutes_while_they_hold(key):
    a = [(key, "x", "t")]
    k = (key, "x")
    assert fr.new_alerts(a, {k: NOW}, NOW + 15 * M, 6)[1] == {k: "hold"}
    assert fr.new_alerts(a, {k: NOW}, NOW + 30 * M - fr.REALERT_SLACK - 1, 6)[1] == {k: "hold"}
    # the 15-minute timer's second run, a few seconds early: reported again
    assert fr.new_alerts(a, {k: NOW}, NOW + 30 * M - 5, 6) == (a, {k: "repeat"})
    # the others keep realert_hours
    b = [("origin_behind_hours", "master", "t")]
    assert fr.new_alerts(b, {("origin_behind_hours", "master"): NOW}, NOW + 30 * M, 6)[0] == []


@pytest.mark.parametrize("minutes", [30, 120])
def test_starved_alert_repeats_through_the_store_at_configured_interval(env, capsys, minutes):
    if minutes == 120:
        Path(env["argv"][5]).write_text("realert_minutes: {coder_starved_minutes: 120}\n")
    env["state"]["data"] = data(coders=CODERS[:1], tasks=[done_on("mml-coder2", NOW - H)])
    interval = minutes * M - fr.REALERT_SLACK
    repeat = NOW + interval
    second_repeat = repeat + interval
    for t, printed in ((NOW, True), (repeat - 1, False), (repeat, True), (repeat + M, False), (second_repeat, True)):
        assert fr.main(at(env, t)) == int(printed)
        assert ("ALERT coder_starved_minutes mml-coder2" in capsys.readouterr().out) is printed, t
    env["state"]["data"]["tasks"].append(coder_task("q", created=second_repeat + M))  # a task is queued: the alert clears
    fr.main(at(env, second_repeat + 2 * M))
    assert "coder_starved_minutes" not in capsys.readouterr().out


def test_dry_run_uses_configured_realert_minutes(env, capsys):
    Path(env["argv"][5]).write_text("realert_minutes: {coder_starved_minutes: 1}\n")
    env["state"]["data"] = data(coders=CODERS[:1], tasks=[done_on("mml-coder2", NOW - H)])
    assert fr.main(at(env, NOW)) == 1
    capsys.readouterr()
    for elapsed, expected in ((M - 1, 0), (M, 1)):
        assert fr.main(at(env, NOW + elapsed) + ["--dry-run"]) == expected
        assert f"{expected} new alert(s)" in capsys.readouterr().out


# ---- m7-retrotool8 r1 (retro 2026-11-27 #3): the task-state checks on the production path. The tests above write Servbot's events by
# hand; these make every transition with Servbot's own code (do_start, add_job + cmd_park, finish_job, cmd_release, cmd_fail,
# cmd_retry, complete), on its clock, so a change in what Servbot writes (a state, an event's name or fields, `finished`) shows here as
# a disagreement between flowreport's idle clock and Servbot's pick_next. ---
@pytest.fixture
def sbreal(sbq, monkeypatch, tmp_path):
    """sbq plus Servbot's transitions at a test clock: `at(t)` sets it; role checks (pane identity) are the only part left out."""
    import types
    core = fr.servbot_core()
    clock = [NOW - 9 * H]
    monkeypatch.setattr(core, "time", types.SimpleNamespace(time=lambda: clock[0], sleep=lambda s: None))
    for name in ("need_own_task", "need_orchestrator_role", "need_orchestrator"):
        monkeypatch.setattr(core, name, lambda *a, **k: None)
    monkeypatch.setattr(core, "is_worker", lambda *a, **k: False)     # the orchestrator's call (no worker marker)
    monkeypatch.setattr(sbq.servbot, "queue_config", lambda name: {"panes": {}, "done_markers": None, "root": str(tmp_path)})
    report = tmp_path / "report.md"
    report.write_text("done\nSTATUS: DONE\n")
    ns = lambda **kw: types.SimpleNamespace(orchestrator=True, unbind=False, reason=None, report=str(report), **kw)

    class R:
        q = sbq

        def at(self, ts):
            clock[0] = ts
            return self

        def start(self, id, pane="mml-coder3", lane="lane3"):
            with sbq.servbot.tx() as db:
                core.do_start(sbq.servbot, db, id, pane, lane)

        def park(self, id):
            jid = core.add_job(sbq.servbot, "mml", "command", {"cmd": "x"}, task=id)
            core.cmd_park(sbq.servbot, ns(id=id, job=[jid]))
            return jid

        def job_done(self, jid):
            with sbq.servbot.tx() as db:
                core.finish_job(sbq.servbot, db, jid, "done")

        def release(self, id):
            core.cmd_release(sbq.servbot, ns(id=id))

        def fail(self, id):
            core.cmd_fail(sbq.servbot, ns(id=id))

        def retry(self, id):
            core.cmd_retry(sbq.servbot, ns(id=id))

        def done(self, id):
            core.cmd_done(sbq.servbot, ns(id=id))

        def cancel(self, id):
            core.cmd_cancel(sbq.servbot, ns(id=id))

        def drop_last_event(self):
            """The latest transition lost from the log (an unreadable or rotated events.log line)."""
            lines = sbq.events.read_text().splitlines(keepends=True)
            sbq.events.write_text("".join(lines[:-1]))

        def state(self, id):
            return sbq.db.execute("SELECT state FROM tasks WHERE id=?", (id,)).fetchone()[0]
    yield R()


def test_retrotool8_blocked_readiness_through_servbot_park_ready_resume_and_done(sbreal):
    """Blocked readiness: a holder of an overlapping claim that Servbot parks on a job, wakes `ready` and resumes keeps the
    candidate blocked the whole time (no free coder, no alert, pick_next None); its `done` unblocks it from that moment, and the
    alert fires only once the threshold has passed after it (the valid counterpart: the same queue once the holder is done)."""
    s, q = sbreal, sbreal.q
    q.add("hold", claims=["tools/flowreport.py"], created=NOW - 3 * H)
    q.add("cand", claims=["tools/"], created=NOW - 3 * H)
    s.at(NOW - 2 * H).start("hold")
    jid = s.at(NOW - 90 * M).park("hold")
    for when, step in ((NOW - 70 * M, lambda: s.job_done(jid)), (NOW - 60 * M, lambda: s.start("hold"))):
        free, a, servbot_would = q.report()
        assert "cand" not in q.runnable() and not servbot_would and free == [] and not a, (s.state("hold"), q.runnable())
        s.at(when)
        step()
    assert s.state("hold") == "running"
    s.at(NOW - 10 * M).done("hold")
    free, a, servbot_would = q.report()
    assert servbot_would and q.runnable() == {"cand": NOW - 10 * M} and free[0]["idle"] == 10 * M and not a
    s.q.set("hold", finished=NOW - 25 * M)
    q.events.write_text(q.events.read_text().replace(fr_iso(NOW - 10 * M), fr_iso(NOW - 25 * M)))
    assert keys(q.report()[1]) == ["coder_idle_minutes"]


def test_retrotool8_a_genuine_release_through_servbot_and_a_cancel_that_was_none(sbreal):
    """Claim-release transitions: cmd_release of a running holder (queued again, no `finished`) starts the candidate's clock at the
    release; a queued overlapping task cancelled later (never a holder) does not move it. Failing control: the holder still
    running -> blocked."""
    s, q = sbreal, sbreal.q
    q.add("hold", claims=["tools/flowreport.py"], created=NOW - 3 * H)
    q.add("other", model="sonnet", claims=["tools/flowreport.py"], created=NOW - 3 * H)
    q.add("cand", claims=["tools/"], created=NOW - 3 * H)
    s.at(NOW - 2 * H).start("hold")
    assert q.report()[:3] == ([], [], False)
    s.at(NOW - 30 * M).release("hold")
    assert s.state("hold") == "queued"
    s.at(NOW - 2 * M).cancel("other")
    free, a, servbot_would = q.report()
    assert servbot_would and q.runnable()["cand"] == NOW - 30 * M and free[0]["idle"] == 30 * M
    assert keys(a) == ["coder_idle_minutes"]


def test_retrotool8_a_missing_latest_exit_never_falls_back_to_an_earlier_attempt(sbreal):
    """Missing latest exits: the holder fails (attempt 1), is retried and started again (attempt 2), and attempt 2's exit is lost
    from the log. A fail sets `finished`: the clock starts there; a release does not: the clock starts late (now), never at
    attempt 1's fail or retry. Valid counterpart: the exit in the log -> its time."""
    s, q = sbreal, sbreal.q
    q.add("hold", claims=["tools/flowreport.py"], created=NOW - 4 * H)
    q.add("cand", claims=["tools/"], created=NOW - 4 * H)
    s.at(NOW - 3 * H).start("hold")
    s.at(NOW - 150 * M).fail("hold")
    s.at(NOW - 140 * M).retry("hold")
    s.at(NOW - H).start("hold")
    assert "cand" not in q.runnable()
    s.at(NOW - 30 * M).fail("hold")
    assert q.runnable()["cand"] == NOW - 30 * M                       # the counterpart: attempt 2's exit logged
    s.drop_last_event()
    assert q.runnable()["cand"] == NOW - 30 * M                       # lost: the row's `finished` (attempt 2's), not 150 min
    s.at(NOW - 20 * M).retry("hold")
    s.at(NOW - 15 * M).start("hold")
    s.at(NOW - 10 * M).release("hold")                                # a release sets no `finished`
    assert q.runnable()["cand"] == NOW - 10 * M
    s.drop_last_event()
    assert q.runnable()["cand"] == NOW and not q.report()[1]          # lost: now, never the earlier fail or retry


def fr_iso(ts):
    return __import__("datetime").datetime.fromtimestamp(ts).astimezone().isoformat(timespec="seconds")


# ---- m7-flowalias1: overlay aliases and task labels agree with Servbot's dispatcher ---------------------
@pytest.mark.parametrize("fallback", [False, True])
@pytest.mark.parametrize("alias,model,kind,provider", [
    ("opus", "claude-opus-5-5", "claude", "anthropic"),
    ("neon", "gemini-4-neon", "agy", "google"),
])
@pytest.mark.parametrize("overlay_model", [None, "alias", "label"])
def test_flowalias_overlay_dispatch(sbq, tmp_path, monkeypatch, fallback, alias, model, kind, provider, overlay_model):
    import yaml
    core = fr.servbot_core()
    from servbot import dispatch
    cfgdir = tmp_path / "config"
    cfgdir.mkdir()
    raw = {"root": str(tmp_path), "overlay": "choices.yaml", "models": {
        model: {"agent": kind, "provider": provider}, alias: {"model": model}},
        "panes": {"coder": {"model": model, "effort": "medium", "lane": "test", "sections": ["Coder rules"],
                             "worktree": "task", "labels": {"pool": "test"}}}}
    (cfgdir / "servbot.yaml").write_text(yaml.safe_dump(raw))
    override = {} if overlay_model is None else {"panes": {"coder": {"model": alias if overlay_model == "alias" else model}}}
    (cfgdir / "choices.yaml").write_text(yaml.safe_dump(override))
    merged = fr.cfgoverlay.load(cfgdir / "servbot.yaml")
    cfg = dict(merged, name="mml", path=cfgdir / "servbot.yaml", models=core.parse_models("mml", merged["models"]), root=tmp_path)
    oracle = dispatch.load_panes(cfg)["coder"]
    if fallback:
        monkeypatch.setattr(fr, "servbot_core", lambda: None)
    c, = fr._servbot_coders(tmp_path)
    assert c["kind"] == oracle["kind"] == kind
    assert c["dispatch_labels"] == core.pane_labels(cfg, merged["panes"]["coder"])
    assert fr.dispatchable(c, agent_rec(c))
    sbq.add("q", model=model, effort="medium", labels=json.dumps({"provider": provider, "pool": "test"}))
    def would():
        return core.pick_next(sbq.db, "mml", core.pane_labels(cfg, merged["panes"]["coder"]), "test", roles=("code",), cfg=cfg)
    tasks = sbq.tasks()
    assert would()["id"] == "q"
    assert [r[2] for r in fr.ready_for(c, tasks, {t["id"]: t for t in tasks}, NOW)] == ["q"]
    f, a = run(data(coders=[c], tasks=tasks))
    assert not starved(a) and not f["starved_coders"]
    busy = dict(coder_task("busy", model=model, state="running"), pane="coder")
    f, a = run(data(coders=[c], tasks=tasks + [busy]))
    assert f["type_last_tasks"][model]["queued"] == 1 and not last_task_alerts(a)
    # Labels, effort and lane must match on the same pane, including legacy aliases in task rows.
    for changes, expected in [({"model": alias}, True), ({"effort": ">=low"}, True),
                              ({"effort": "high"}, False), ({"labels": json.dumps({"provider": "wrong"})}, False),
                              ({"lane": "other"}, False)]:
        row = dict(model=model, effort="medium", labels=json.dumps({"pool": "test"}), lane=None) | changes
        sbq.set("q", **row)
        tasks = sbq.tasks()
        by_id = {t["id"]: t for t in tasks}
        assert (would() is not None) == expected
        assert bool(fr.ready_for(c, tasks, by_id, NOW)) == expected
        f, a = run(data(coders=[c], tasks=tasks))
        assert bool(starved(a)) == (not expected)
        f, a = run(data(coders=[c], tasks=tasks + [busy]))
        assert f["type_last_tasks"][model]["queued"] == int(expected)
        assert bool(last_task_alerts(a)) == (not expected)


@pytest.mark.parametrize("fallback", [False, True])
def test_flowalias_label_inheritance_and_overrides(tmp_path, monkeypatch, fallback):
    import yaml
    core = fr.servbot_core()
    if core is None:
        pytest.skip("Servbot is needed as the independent label oracle")
    raw = {"models": {"real": {"agent": "codex"},
                      "alias": {"model": "real", "effort": "high", "labels": {"pool": "a", "zone": "west", "number": 3}}},
           "panes": {"coder": {"model": "alias", "lane": "lane", "worktree": "task",
                               "effort": "medium", "labels": {"pool": "b", "number": 4}}}}
    cfgdir = tmp_path / "config"
    cfgdir.mkdir()
    (cfgdir / "servbot.yaml").write_text(yaml.safe_dump(raw))
    cfg = dict(raw, models=core.parse_models("mml", raw["models"]))
    oracle = core.pane_labels(cfg, raw["panes"]["coder"])
    if fallback:
        monkeypatch.setattr(fr, "servbot_core", lambda: None)
    c, = fr._servbot_coders(tmp_path)
    assert c["dispatch_labels"] == oracle
    for model, effort, labels in [("alias", None, {}), ("alias", "medium", {"pool": "b"}),
                                  ("real", ">=low", {"agent": "codex", "zone": "west"}),
                                  ("real", "high", {}), ("real", None, {"pool": "a"})]:
        row = {"model": model, "effort": effort, "labels": json.dumps(labels)}
        expected = core.labels_mismatch(cfg, core.task_labels(cfg, row), oracle) is None
        assert fr.task_matches(c, row) == expected
        assert fr.task_matches(c, dict(row, labels=labels)) == expected


@pytest.mark.parametrize("models,reason", [
    (["codex"], "models"),
    ({"alias": {"effort": "high"}}, "agent"),
    ({"real": {"agent": "codex"}, "alias": {"model": "real", "labels": {"pool": []}}}, "label"),
    ({"real": {"agent": "codex", "provider": 12}}, "provider"),
    ({"real": {"agent": "codex"}, "alias": {"model": "missing"}}, "model"),
    ({"real": "codex"}, "agent"),
])
def test_malformed_models_are_collection_errors(env, tmp_path, monkeypatch, capsys, models, reason):
    import yaml
    monkeypatch.setattr(fr, "servbot_core", lambda: None)
    cfgdir = tmp_path / "bad-models" / "config"
    cfgdir.mkdir(parents=True)
    (cfgdir / "servbot.yaml").write_text(yaml.safe_dump({"models": models, "panes": {}}))
    with pytest.raises(fr.CollectError, match=reason):
        fr._servbot_coders(cfgdir.parent)
    monkeypatch.setattr(fr, "collect", lambda *a: fr._servbot_coders(cfgdir.parent))
    assert fr.main(env["argv"]) == 2
    err = capsys.readouterr().err
    assert err.startswith("flowreport: error: ") and reason in err
    assert len(err.splitlines()) == 1 and "Traceback" not in err


# m7-alertquiet1: parked jobs and accepted episodes (synthetic only).
@pytest.mark.parametrize("state,finished,alert", [("open", None, False), ("closed", NOW - 11 * M, True),
                                                 ("closed", NOW - 10 * M, False), ("closed", NOW - M, False)])
def test_starved_live_job_and_closed_job_lost_wake(state, finished, alert):
    parked = coder_task("p", lane="decomp", state="parked", started=NOW - 3 * H)
    jobs = [{"id": "j1", "task": "p", "state": state, "finished": finished}]
    d = data(coders=CODERS[:1], tasks=[parked], jobs=jobs, parked_at={"p": NOW - H})
    f, a = run(d)
    assert bool(starved(a)) == alert
    if alert:
        assert "lost wake: parked task(s) p have closed jobs and have not resumed" in next(t for k, _, t in a if k == "coder_starved_minutes")
        assert f["starved_coders"][0]["idle"] == 11 * M
        down = fr.parse_mjs_hosts(REAL_MJS_HOSTS.replace("online", "disabled"))
        assert keys(run(dict(d, mjs_load={"slots": down}))[1]) == ["coder_starved_minutes"]
    # An unrelated open job cannot reserve this coder.
    jobs[0]["task"] = "another-task"
    assert starved(run(d)[1])


def test_starved_waits_for_all_jobs_and_uses_latest_finish():
    parked = coder_task("p", lane="decomp", state="parked", started=NOW - 3 * H)
    jobs = [{"id": "j1", "task": "p", "state": "closed", "finished": NOW - H},
            {"id": "j2", "task": "p", "state": "open", "finished": None}]
    d = data(coders=CODERS[:1], tasks=[parked], jobs=jobs)
    assert not starved(run(d)[1])
    jobs[1].update(state="closed", finished=NOW - M)
    assert not starved(run(d)[1])
    assert run(d)[0]["starved_coders"][0]["idle"] == M


def test_queue_alert_names_parked_coders_without_changing_queue_count():
    running = dict(coder_task("running", state="running"), pane="mml-coder2")
    parked = coder_task("parked", lane="decomp", state="parked")
    d = data(coders=CODERS[:1], tasks=[running, parked], jobs=[{"id": "j1", "task": "parked", "state": "open", "created": NOW}])
    _, a = run(d)
    text = next(t for k, _, t in a if k == "coder_type_queue_below")
    assert "0 opus task(s) are queued" in text
    assert text.endswith("parked on live jobs: mml-coder2 parked")
    d["jobs"][0]["state"] = "closed"
    assert next(t for k, _, t in run(d)[1] if k == "coder_type_queue_below").endswith("parked on live jobs: none")


def add_acceptance(env, at, text):
    store = fs.FlowStore.open_existing_rw(env["orch"] / "flow.db")
    try:
        with store.transaction():
            store.add_retro_row(at, "2026-12-01", "alert", None, "", "", "", text)
    finally:
        store.close()


@pytest.mark.parametrize("dry", [False, True])
def test_accepted_short_repeat_stays_quiet_then_six_hour_repeat(env, capsys, dry):
    env["state"]["data"] = data(coders=CODERS[:1], tasks=[done_on("mml-coder2", NOW - H)])
    assert fr.main(at(env, NOW)) == 1
    add_acceptance(env, NOW + M, "coder_starved_minutes mml-coder2 ACCEPTED: backlog dry")
    argv = ["--dry-run"] if dry else []
    assert fr.main(at(env, NOW + 121 * M) + argv) == 0
    assert fr.main(at(env, NOW + 6 * H) + argv) == 0
    assert fr.main(at(env, NOW + 6 * H + M) + argv) == 1
    if not dry:
        assert fr.main(at(env, NOW + 6 * H + 32 * M)) == 0  # subsequent reminders also six hours apart


@pytest.mark.parametrize("change", ["task", "reason", "clear", "pane"])
def test_accepted_cause_changes_report_immediately(env, change, capsys):
    d = data(coders=CODERS[:1], tasks=[done_on("mml-coder2", NOW - H)])
    env["state"]["data"] = d
    assert fr.main(at(env, NOW)) == 1
    add_acceptance(env, NOW + M, "coder2 starved ACCEPTED: backlog dry")
    assert fr.main(at(env, NOW + 2 * M)) == 0
    if change == "task":
        d["tasks"] = [done_on("mml-coder2", NOW - 20 * M, id="new-task")]
    elif change == "reason":
        d["tasks"] = [coder_task("lost", lane="decomp", state="parked", started=NOW - H)]
        d["jobs"] = [{"id": "j", "task": "lost", "state": "closed", "finished": NOW - 20 * M}]
    elif change == "clear":
        d["coders"] = []
        assert fr.main(at(env, NOW + 3 * M)) == 0
        d["coders"] = CODERS[:1]
    else:
        d["coders"] = [dict(CODERS[0], pane="new-pane")]
        d["agent_states"] = {"new-pane": agent_rec(d["coders"][0])}
    assert fr.main(at(env, NOW + 4 * M)) == 1
    assert fr.main(at(env, NOW + 5 * M)) == 0  # changed cause notified once


@pytest.mark.parametrize("text,match", [("coder2 starved ACCEPTED", True),
    ("coder_starved_minutes mml-coder2 ACCEPTED", True), ("coder20 starved ACCEPTED", False),
    ("coder2 starved NOT accepted", False), ("coder2 starved; coder3 starved ACCEPTED", False),
    ("coder_type_queue_below coder2 ACCEPTED", False), ("coder2 starved handled", False)])
def test_acceptance_matching_is_scoped_and_requires_accepted(text, match):
    assert fr.disposition_accepts(text, "coder_starved_minutes", "mml-coder2") == match


@pytest.mark.parametrize("text,match", [
    ("20:2x coder3 starved ACCEPTED: ... resume on a free Sol coder ...", False),
    ("01:4x pane_idle mml-coder (wincfg1) + ... coder2 starved (Opus) = accepted: ...", False),
    ("the Sol coder is starved ACCEPTED (coder3)", False),
    ("Opus coder starved, backlog dry ACCEPTED", False),
    ("mml-coder starved ACCEPTED", True),
    ("coder1 starved ACCEPTED", True),
    ("coder starved ACCEPTED", False),
    ("mml-coder waiting, coder3 starved ACCEPTED", False),
    ("mml-coder starved ACCEPTED, coder3 waiting", True),
    ("mml-coder waiting. coder3 starved ACCEPTED", False),
    ("mml-coder starved. coder3 ACCEPTED", False),
    ("mml-coder starved + coder3 ACCEPTED", False),
    ("x-mml-coder starved ACCEPTED", False),
    ("mml-coder-extra starved ACCEPTED", False),
])
def test_first_coder_acceptance_does_not_borrow_other_panes(text, match):
    assert fr.disposition_accepts(text, "coder_starved_minutes", "mml-coder") == match


@pytest.mark.parametrize("text,model,match", [
    ("20:2x coder3 starved ACCEPTED: ... resume on a free Sol coder ...", "sol", False),
    ("01:4x pane_idle mml-coder (wincfg1) + ... coder2 starved (Opus) = accepted: ...", "opus", False),
    ("Opus coder starved, backlog dry ACCEPTED", "opus", True),
])
def test_first_coder_acceptance_with_coder_record(text, model, match):
    coder = {"pane": "mml-coder", "model": model}
    assert fr.disposition_accepts(text, "coder_starved_minutes", "mml-coder", coder) == match


@pytest.mark.parametrize("text,subject,match", [
    ("mml-coder starved, coder3 ACCEPTED", "mml-coder", False),
    ("mml-coder starved, coder3 ACCEPTED", "mml-coder3", False),
    ("mml-coder starved, coder3 starved ACCEPTED", "mml-coder", False),
    ("mml-coder starved, coder3 starved ACCEPTED", "mml-coder3", True),
    ("coder3 starved, mml-coder ACCEPTED", "mml-coder3", False),
    ("coder3 starved, mml-coder ACCEPTED", "mml-coder", False),
    ("coder3 starved, mml-coder starved ACCEPTED", "mml-coder3", False),
    ("coder3 starved, mml-coder starved ACCEPTED", "mml-coder", True),
    ("mml-coder starved ACCEPTED, coder3 starved", "mml-coder", True),
    ("mml-coder starved ACCEPTED, coder3 starved", "mml-coder3", False),
    ("MML-CODER coder_starved_minutes, CODER3 ACCEPTED", "mml-coder", False),
    ("mml-coder starved, coder3 waits, coder1 starved ACCEPTED", "mml-coder", True),
])
def test_comma_acceptance_stops_at_other_pane(text, subject, match):
    coder = {"pane": subject, "model": "sol"}
    assert fr.disposition_accepts(text, "coder_starved_minutes", subject, coder) == match


@pytest.mark.parametrize("text,match", [
    ("coder2 waits, coder3 starved ACCEPTED", False),
    ("coder2 starved ACCEPTED, coder3 waits", True),
    ("coder2 coder_starved_minutes ACCEPTED, coder3 waits", True),
    ("coder2 waits + coder3 starved ACCEPTED", False),
    ("coder2 waits. coder3 starved ACCEPTED", False),
])
def test_multi_pane_acceptance_requires_direct_alert(text, match):
    assert fr.disposition_accepts(text, "coder_starved_minutes", "mml-coder2", CODERS[0]) == match


@pytest.mark.parametrize("text,subject,match", [
    # flowcarry1 review #1: a leading ACCEPTED label, and a pane named only in an aside, accept the subject they name directly
    ("ACCEPTED: coder3 starved, coder2 waits", "mml-coder3", True),
    ("ACCEPTED: coder3 starved, coder2 waits", "mml-coder2", False),
    ("ACCEPTED coder3 coder_starved_minutes, coder2 waits", "mml-coder3", True),
    ("coder3 starved (coder2 holds wincfg1) ACCEPTED", "mml-coder3", True),
    ("coder3 starved (coder2 holds wincfg1) ACCEPTED", "mml-coder2", False),
    # the order rule still holds: a mid-clause ACCEPTED belongs to the pane before it, and an open aside is no aside
    ("mml-coder starved ACCEPTED, coder3 starved", "mml-coder3", False),
    ("ACCEPTED: coder2 waits, coder3 starved", "mml-coder3", False),
    ("mml-coder starved, coder3 ACCEPTED", "mml-coder", False),
    ("coder3 starved (coder2 holds wincfg1 ACCEPTED", "mml-coder3", False),
    ("coder3 starved (coder2 ACCEPTED)", "mml-coder2", False),
])
def test_multi_pane_acceptance_label_and_aside(text, subject, match):
    coder = {"pane": subject, "model": "sol"}
    assert fr.disposition_accepts(text, "coder_starved_minutes", subject, coder) == match


@pytest.mark.parametrize("legacy_fields", [(), ("reason",)])
def test_accepted_legacy_starvation_figures_keep_model_and_since(env, legacy_fields):
    env["state"]["data"] = data(coders=CODERS[:1], tasks=[done_on("mml-coder2", NOW - H)])
    assert fr.main(at(env, NOW)) == 1
    # Model a stored run from before task/reason were recorded, without changing live inputs.
    with sqlite3.connect(env["orch"] / "flow.db") as con:
        row = con.execute("SELECT id, figures FROM runs ORDER BY id DESC LIMIT 1").fetchone()
        figures = json.loads(row[1])
        for coder in figures["starved_coders"]:
            coder.pop("task", None)
            coder.pop("reason", None)
            for field in legacy_fields:
                coder[field] = None
        con.execute("UPDATE runs SET figures=? WHERE id=?", (json.dumps(figures), row[0]))
    add_acceptance(env, NOW + M, "coder2 starved ACCEPTED")
    # Later events also compare against the legacy anchor, rather than invalidating it.
    assert fr.main(at(env, NOW + 121 * M)) == 0
    env["state"]["data"]["tasks"] = [done_on("mml-coder2", NOW + 100 * M)]
    assert fr.main(at(env, NOW + 122 * M)) == 1


@pytest.mark.parametrize("value", ["null", "-1", ".nan", "soon", "true"])
def test_invalid_accepted_interval(tmp_path, value):
    cfg = tmp_path / "cfg.yaml"
    cfg.write_text("accepted_realert_hours: " + value)
    with pytest.raises(fr.CollectError, match="accepted_realert_hours"):
        fr.load_config(cfg)


def test_configurable_accepted_repeat_and_nonaccepted_control():
    a = [("coder_type_queue_below", "opus", "queue below")]
    key = a[0][:2]
    assert not fr.new_alerts(a, {key: NOW}, NOW + 2 * H, 6, accepted={key: (NOW, True)}, accepted_hours=3)[0]
    assert fr.new_alerts(a, {key: NOW}, NOW + 3 * H, 6, accepted={key: (NOW, True)}, accepted_hours=3)[0] == a
    assert fr.new_alerts(a, {key: NOW}, NOW + 31 * M, 6)[0] == a


def test_accepted_generic_reason_and_threshold_return(env):
    env["state"]["data"] = behind()
    assert fr.main(at(env, NOW)) == 1
    add_acceptance(env, NOW + M, "origin_behind_hours master ACCEPTED: waiting to publish")
    assert fr.main(at(env, NOW + 2 * M)) == 0
    env["state"]["data"]["ahead"] = 0  # threshold crossed the other way
    assert fr.main(at(env, NOW + 3 * M)) == 0
    env["state"]["data"]["ahead"] = 2
    assert fr.main(at(env, NOW + 4 * M)) == 1


def test_accepted_task_identity_changes_even_with_same_finish_time(env):
    d = data(coders=CODERS[:1], tasks=[done_on("mml-coder2", NOW - H, id="old")])
    env["state"]["data"] = d
    assert fr.main(at(env, NOW)) == 1
    add_acceptance(env, NOW + M, "coder2 starved ACCEPTED")
    d["tasks"][0]["id"] = "new"
    assert fr.main(at(env, NOW + 2 * M)) == 1


def test_replay_counts_only_proven_parked_job_and_accepted_emissions(env, tmp_path):
    from alertquiet_replay import replay
    d = data(coders=CODERS[:1], tasks=[done_on("mml-coder2", NOW - H)])
    env["state"]["data"] = d
    assert fr.main(at(env, NOW)) == 1
    add_acceptance(env, NOW + M, "coder2 starved ACCEPTED")
    # The old stream actually emitted this repeat. Create it without the new acceptance planner.
    f, alerts = fr.compute(d, NOW + 31 * M, TH)
    store = fs.FlowStore.open_existing_rw(env["orch"] / "flow.db")
    with store.transaction():
        store.stage_run(NOW + 31 * M, 24, json.dumps(f), {}, alerts,
                        lambda active: fr.new_alerts(alerts, active, NOW + 31 * M, 6), 30)
    store.close()
    sb = tmp_path / "servbot.db"
    with sqlite3.connect(sb) as con:
        con.execute("CREATE TABLE jobs (id TEXT, task TEXT, created REAL, finished REAL)")
        con.execute("INSERT INTO jobs VALUES ('j1','parked',?,?)", (NOW - M, NOW + 10 * M))
    events = tmp_path / "events.log"
    events.write_text(f"{datetime_iso(NOW - 2 * M)} task-start queue=mml id=parked pane=mml-coder2 lane=decomp\n"
                      f"{datetime_iso(NOW - M)} task-park queue=mml id=parked jobs=j1 lane=decomp\n"
                      f"{datetime_iso(NOW + 10 * M)} task-ready queue=mml id=parked job=j1\n")
    day = time.strftime("%Y-%m-%d", time.localtime(NOW))
    counts, parked, accepted = replay(env["orch"] / "flow.db", sb, events, day)
    assert counts["coder_starved_minutes"] == 2
    assert parked["coder_starved_minutes"] == 1
    assert accepted["coder_starved_minutes"] == 1


@pytest.mark.parametrize("text,match", [("Opus dry ACCEPTED", True), ("astra dry ACCEPTED", False),
                                       ("coder3 Opus starved ACCEPTED", False), ("Opus NOT accepted", False)])
def test_accepted_starvation_uses_existing_model_matching(text, match):
    assert fr.disposition_accepts(text, "coder_starved_minutes", "mml-coder2", CODERS[0]) == match


# ---- the wake watchdog through main (m7-retrotool24; tools/orch/orchwatch.py has the unit tests) ---------------------------------

def stalled_tip(poll_age_min=45):
    """A tip ready for 40 minutes (tip_ready_minutes holds) and a last wake poll poll_age_min old."""
    t = open_tip(1, status="ready")
    t["tips"][0]["job"] = "j1"
    t["tips"][0]["reviews"] = [{"review": "r1"}]
    return data(tasks=[task("r1", role="review", finished=NOW - 45 * M)], jobs=[{"id": "j1", "finished": NOW - 40 * M}],
                last_poll=NOW - poll_age_min * M, **t)


def watchdog_calls(env):
    return [c for c in env["calls"] if c[:3] == ["herdr", "agent", "prompt"] and c[4].startswith("Flow watchdog")
            or c[:3] == ["herdr", "notification", "show"]]


def test_watchdog_prompts_once_then_notifies_the_user_then_clears_on_a_new_poll(env):
    env["state"]["data"] = stalled_tip()
    fr.main(env["argv"] + ["--notify-agent", "fable"])
    w = watchdog_calls(env)
    assert len(w) == 1 and w[0][3] == "mml-orchestrator" and "tip_ready_minutes" in w[0][4]  # the agent comes from the config
    assert (env["orch"] / "watchdog-state.json").exists()
    fr.main(at(env, NOW + 15 * M) + ["--notify-agent", "fable"])
    w = watchdog_calls(env)
    assert [c[1] for c in w] == ["agent", "notification"]
    fr.main(at(env, NOW + 30 * M) + ["--notify-agent", "fable"])
    assert len(watchdog_calls(env)) == 2
    env["state"]["data"] = stalled_tip(poll_age_min=-40)  # the orchestrator polled at NOW + 40m
    fr.main(at(env, NOW + 45 * M) + ["--notify-agent", "fable"])
    assert not (env["orch"] / "watchdog-state.json").exists() and len(watchdog_calls(env)) == 2


def test_watchdog_is_silent_without_notify_agent_and_writes_nothing_in_a_dry_run(env, capsys):
    env["state"]["data"] = stalled_tip()
    fr.main(env["argv"])
    assert watchdog_calls(env) == []
    fr.main(env["argv"] + ["--dry-run"])
    assert "orchwatch: dry run: would prompt mml-orchestrator" in capsys.readouterr().out
    assert watchdog_calls(env) == [] and not (env["orch"] / "watchdog-state.json").exists()


def test_watchdog_herdr_unavailable_never_fails_the_run(env, monkeypatch, capsys):
    env["state"]["data"] = stalled_tip()
    def no_herdr(cmd, cwd=None, **kw):
        raise fr.CollectError(f"cannot run {cmd[0]}: [Errno 2] No such file or directory")
    monkeypatch.setattr(fr, "_run", no_herdr)
    assert fr.main(env["argv"] + ["--notify-agent", "fable"]) == 1  # the run's own result (a new alert), not 2
    assert "orchwatch: warning: herdr agent prompt mml-orchestrator failed" in capsys.readouterr().err
    assert not (env["orch"] / "watchdog-state.json").exists()


def test_watchdog_config_section_is_validated(env, capsys):
    cfgp = Path(env["argv"][env["argv"].index("--config") + 1])
    cfgp.write_text("watchdog:\n  poll_stale_minutes: 60\n  agent: orch2\n")
    env["state"]["data"] = stalled_tip(poll_age_min=45)
    fr.main(env["argv"] + ["--notify-agent", "fable"])
    assert watchdog_calls(env) == []  # 45m < 60m
    env["state"]["data"] = stalled_tip(poll_age_min=61)
    fr.main(at(env, NOW + M) + ["--notify-agent", "fable"])
    assert [c[3] for c in watchdog_calls(env)] == ["orch2"]
    cfgp.write_text("watchdog:\n  bogus: 1\n")
    assert fr.main(env["argv"]) == 2
    assert "watchdog: unknown key bogus" in capsys.readouterr().err


@pytest.mark.parametrize("text, hours", [("coder_type_queue_below astra ACCEPTED until changed: paused", math.inf),
    ("ACCEPTED until it changes", math.inf), ("x ACCEPTED for 12h: overnight", 12.0), ("ACCEPTED for 1.5 hours", 1.5),
    ("coder2 starved ACCEPTED", None), ("ACCEPTED: unchanged backlog", None)])
def test_acceptance_hours_reads_the_time_a_disposition_states(text, hours):
    assert fr.acceptance_hours(text) == hours


def test_an_until_changed_acceptance_has_no_time_cap_but_a_changed_cause_still_repeats():
    a = [("coder_type_queue_below", "opus", "queue below")]
    key = a[0][:2]
    assert not fr.new_alerts(a, {key: NOW}, NOW + 30 * H, 6, accepted={key: (NOW, True, math.inf)}, accepted_hours=6)[0]
    assert fr.new_alerts(a, {key: NOW}, NOW + 30 * M, 6, accepted={key: (NOW, False, math.inf)}, accepted_hours=6)[0] == a
    assert fr.new_alerts(a, {key: NOW}, NOW + 3 * H, 6, accepted={key: (NOW, True, 2.0)}, accepted_hours=6)[0] == a


def _queue_below_world(env):
    d = data(coders=CODERS[:1], tasks=[dict(coder_task("t1", state="running"), pane="mml-coder2")])
    env["state"]["data"] = d
    return d


def _fired(env, t, capsys):
    fr.main(at(env, t))
    return "coder_type_queue_below" in capsys.readouterr().out


@pytest.mark.parametrize("until", [True, False])
def test_queue_below_acceptance_survives_task_changes_and_until_changed_survives_six_hours(env, capsys, until):
    """m7-slwake1 item 3: the gpt-6.2-astra alert fired 9 times in 6 h while ACCEPTED (its lane was off on purpose): the tasks the
    coders are on were part of the cause, so every new task ended the acceptance; and an acceptance lasted 6 h at most."""
    d = _queue_below_world(env)
    assert _fired(env, NOW, capsys)
    add_acceptance(env, NOW + M, "coder_type_queue_below opus ACCEPTED" + (" until changed" if until else "") + ": opus paused")
    assert not _fired(env, NOW + 31 * M, capsys)
    d["tasks"] = [dict(coder_task("t2", state="running"), pane="mml-coder2")]      # another task: the same cause
    assert not _fired(env, NOW + 2 * H, capsys)
    assert _fired(env, NOW + 7 * H, capsys) is not until                          # plain ACCEPTED keeps its 6 h cap
    if until:
        c4 = dict(CODERS[0], pane="mml-coder4", lane="lane4", worktrees=["/home/u/MML1-lane4"])
        d["coders"] = [CODERS[0], c4]                                                # one more opus coder: the subject changed
        d["agent_states"] = {c["pane"]: agent_rec(c) for c in d["coders"]}
        d["tasks"].append(dict(coder_task("t3", state="running", lane="lane4"), pane="mml-coder4"))
        assert _fired(env, NOW + 7 * H + M, capsys)


def _starved_alerts(env, t, capsys):
    fr.main(at(env, t))
    out = capsys.readouterr().out
    return {p for p in ("mml-coder2", "mml-coder3") if f"ALERT coder_starved_minutes {p}" in out}


def _two_starved(env):
    env["state"]["data"] = data(coders=CODERS, tasks=[done_on("mml-coder2", NOW - H, id="d2"),
                                                      done_on("mml-coder3", NOW - H, model="sol", id="d3")])


def test_an_acceptance_time_binds_to_its_own_subject_in_a_shared_row(env, capsys):
    """m7-slwake1 review #1: `coder2 ... for 1h; coder3 ... until changed` in ONE row gave coder2 `until changed` too (the whole row
    was read for the time), so its accepted hour never ran out."""
    _two_starved(env)
    assert _starved_alerts(env, NOW, capsys) == {"mml-coder2", "mml-coder3"}
    add_acceptance(env, NOW + M, "coder2 starved ACCEPTED for 1h; coder3 starved ACCEPTED until changed")
    assert _starved_alerts(env, NOW + 30 * M, capsys) == set()
    assert _starved_alerts(env, NOW + H + 2 * M, capsys) == {"mml-coder2"}   # its hour is over
    assert "mml-coder3" not in _starved_alerts(env, NOW + 7 * H, capsys)       # until changed: still held


def test_two_finite_acceptance_times_in_one_row_each_keep_their_own(env, capsys):
    _two_starved(env)
    assert _starved_alerts(env, NOW, capsys) == {"mml-coder2", "mml-coder3"}
    add_acceptance(env, NOW + M, "coder2 starved ACCEPTED for 1h; coder3 starved ACCEPTED for 3h")
    assert _starved_alerts(env, NOW + H + 2 * M, capsys) == {"mml-coder2"}
    assert "mml-coder3" in _starved_alerts(env, NOW + 3 * H + 2 * M, capsys)


@pytest.mark.parametrize("text, subject, hours", [
    ("coder2 starved ACCEPTED for 1h; coder3 starved ACCEPTED until changed", "mml-coder2", 1.0),
    ("coder2 starved ACCEPTED for 1h; coder3 starved ACCEPTED until changed", "mml-coder3", math.inf),
    ("coder3 starved ACCEPTED until changed, coder2 starved ACCEPTED for 1.5h", "mml-coder2", 1.5),
    ("coder3 starved ACCEPTED until changed, coder2 starved ACCEPTED for 1.5h", "mml-coder3", math.inf),
    ("coder2 starved ACCEPTED for 2h. coder3 starved ACCEPTED", "mml-coder3", None),
    ("ACCEPTED until changed: coder2 starved", "mml-coder2", math.inf),
    ("ACCEPTED for 4h: coder3 starved, coder2 starved ACCEPTED for 1h", "mml-coder2", 1.0)])
def test_accepted_clause_holds_only_the_subjects_own_time(text, subject, hours):
    clause = fr.accepted_clause(text, "coder_starved_minutes", subject)
    assert clause is not None and fr.acceptance_hours(clause) == hours


def test_an_acceptance_time_after_an_aside_naming_another_pane_is_kept(env, capsys):
    """m7-slwake1fix1 review P2: a pane named inside a closed aside cut the disposition at the aside, so `for 1h` was lost and the
    six-hour default muted coder3 for five extra hours (m7-slwake1fix2)."""
    _two_starved(env)
    assert _starved_alerts(env, NOW, capsys) == {"mml-coder2", "mml-coder3"}
    add_acceptance(env, NOW + M, "coder3 starved (coder2 holds wincfg1) ACCEPTED for 1h")
    assert _starved_alerts(env, NOW + 30 * M, capsys) == {"mml-coder2"}       # the aside accepts nothing for coder2
    assert "mml-coder3" in _starved_alerts(env, NOW + H + 2 * M, capsys)       # its hour is over


def test_until_changed_after_an_aside_naming_another_pane_holds(env, capsys):
    _two_starved(env)
    assert _starved_alerts(env, NOW, capsys) == {"mml-coder2", "mml-coder3"}
    add_acceptance(env, NOW + M, "coder3 starved (coder2 holds wincfg1) ACCEPTED until changed")
    assert _starved_alerts(env, NOW + 30 * M, capsys) == {"mml-coder2"}
    assert "mml-coder3" not in _starved_alerts(env, NOW + 7 * H, capsys)       # past the 6 h default: still held


@pytest.mark.parametrize("text, subject, hours", [
    ("coder3 starved (coder2 holds wincfg1) ACCEPTED for 1h", "mml-coder3", 1.0),
    ("coder3 starved (coder2 holds wincfg1) ACCEPTED until changed", "mml-coder3", math.inf),
    ("coder3 starved (coder2 holds wincfg1) ACCEPTED for 1h, coder2 starved ACCEPTED for 3h", "mml-coder3", 1.0),
    ("coder3 starved (coder2 holds wincfg1) ACCEPTED for 1h, coder2 starved ACCEPTED for 3h", "mml-coder2", 3.0)])
def test_accepted_clause_keeps_the_time_after_an_aside(text, subject, hours):
    clause = fr.accepted_clause(text, "coder_starved_minutes", subject)
    assert clause is not None and fr.acceptance_hours(clause) == hours


# ---------------------------------------------------------------------------------------------------------------------------------
# m7-flowunmerged20a: approved unmerged reviews, hand merges in latency, MJS load beside coder_starved_minutes, carried bullets
# ---------------------------------------------------------------------------------------------------------------------------------

REAL_MJS_HOSTS = """\
HOST             STATE    RUNTIME                    SLOTS           MEM        LOAD  NOTE
chris-ubuntu     online   docker                      0/16         0/48G      1.9/32  gpu on; wired
chris-compiler   online   podman                      0/23         0/60G      0.1/24  gpu on; nfs-server
chris-lap-win11  online   wsl:Ubuntu-24.04:podman      0/8         0/24G       0.4/8  linux: may use the whole pool
chris-lap-native online   native                       0/8         0/24G       0.4/8  windows: first claim on the pool
farm             online   farm                      44/160     68G/1024G           -  farm: 3 of 3 taking jobs, off-peak

kept in the cache of farm (farm_cache_keep): 1, 10M
  disc-abc 10M 2026-12-12 10:51
"""

REAL_MERGE_LOG_LINES = [
    "2026-12-24 10:07:08 merged lane4 4fd2f716ed17c46f81032a60899fe9c638c36c39 as f0d5203333 (make check + pc-check + pc + mergetests; push at the next full gate) (MJS 261224-094859-96836b)",
    "2026-12-24 12:09:10 merged lane8 c3ba5338167ab18d585e8c6aeee9e53531201550 as 636107f950 (batch of 3 at 711034946e; make check + pc-check + pc + mergetests; push at the next full gate) (MJS 261224-114221-7462bc)",
    "2026-12-24 12:09:10 merged lane3 64b12f39b9f92bdbe8842ccfdbf0552e5c6c1065 as afba9c2107 (batch of 3 at 711034946e; make check + pc-check + pc + mergetests; push at the next full gate) (MJS 261224-114221-7462bc)",
    "2026-12-08 18:37:25 PUSHED 4846f270cf gate 318 (t873)",
]

REAL_REVIEW_LONGEST_HEADER = (
    "# Review m7-distcap20a r1\n\n"
    "Reviewed `904a8f44881fe12777f0915f647c83c060791360..a240327a8b96402acf2a5dc5ac4edb7d7201b06d` "
    "in `/home/chris/.cache/mml-tmp/distcap/wt` (`dist-cap`) against the assigned brief. No actionable findings.\n"
)
REAL_REVIEW_HALF_FINISHED = "# m7-agykind1 r1 review\n\nNo actionable findings.\n\n## Checks\n"


def _real_git_repo(tmp_path):
    """Create a tiny real git repo (with real git subprocesses) for approved-unmerged and hand-merge tests."""
    repo = tmp_path / "repo"
    repo.mkdir(parents=True, exist_ok=True)

    def g(*args):
        r = subprocess.run(["git", "-C", str(repo), *args], capture_output=True, text=True, check=True)
        return r.stdout.strip()

    g("init", "-b", "mml1-2.0")
    g("config", "user.name", "Test")
    g("config", "user.email", "test@example.com")
    (repo / "a.txt").write_text("base\n")
    g("add", "a.txt")
    g("commit", "-m", "base commit")
    base = g("rev-parse", "HEAD")

    def make_commit(branch_from, new_branch, fname, text, msg):
        g("checkout", "-q", "-B", new_branch, branch_from)
        (repo / fname).parent.mkdir(parents=True, exist_ok=True)
        (repo / fname).write_text(text)
        g("add", fname)
        g("commit", "-m", msg)
        return g("rev-parse", "HEAD")

    return repo, g, base, make_commit


@pytest.mark.parametrize("text, expected_kind, expected_tip", [
    (REAL_REVIEW_LONGEST_HEADER, "ranges", "a240327a8b96402acf2a5dc5ac4edb7d7201b06d"),
    ("Reviewed `/wt`, branch `first-fix`, range `6ade2bc0f7..4256ade3b8`, against brief.", "ranges", "4256ade3b8"),
    ("Reviewed /wt, branch quick-turn, range 4b0ee23f20..c853ea028f against task.", "ranges", "c853ea028f"),
    ("Range 635f1af96a..42a71b8eb0 (merge-all, `/wt`).", "ranges", "42a71b8eb0"),
    ("Worktree /wt, branch key-names. Range 66f2ad2317..6cd58ed17b.", "ranges", "6cd58ed17b"),
    ("Range: BASE c9b8e96a47 (mml1-1.0 merge) .. tip cbf90a5a5f, 4 commits", "ranges", "cbf90a5a5f"),
    ("Reviewed `/home/chris/.cache/mml-tmp/test4/wt`, branch `test4-join`, at `8cdece2e19577cd48a46a1d5624acdc75ea821b2`, against BASE `a3604c26a30272b702f4d0f8b8b46f762b2f9667`.", "ranges", "8cdece2e19577cd48a46a1d5624acdc75ea821b2"),
    ("- MML1 range 1519b52ce3..46dd536885 in ~/MML1-lane8.", "ranges", "46dd536885"),
    ("Review range: none (report only)", "empty", None),
    ("Range: `aaaaaaa..aaaaaaa` (empty: report only)", "ranges", "aaaaaaa"),
    (REAL_REVIEW_HALF_FINISHED, "unreadable", None),
    ("Reviewed the known-good comparison aaaaaaa..bbbbbbb in /wt.", "unreadable", None),
    ("Reviewed `aaaaaaa..bbbbbbb` for comparison with mml1-2.0.", "unreadable", None),
    ("Reviewed `abc123..def456` (6 hex chars, too short)", "unreadable", None),
    ("Reviewed `0123456789abcdef0123456789abcdef012345678..0123456789abcdef0123456789abcdef012345679` (41 hex)", "unreadable", None),
    ("", "unreadable", None),
])
def test_parse_review_range_accepted_and_refused_forms(text, expected_kind, expected_tip):
    kind, payload = fr.parse_review_range(text)
    assert kind == expected_kind
    if expected_kind == "ranges":
        assert payload[0][1] == expected_tip


def test_approved_unmerged_real_git_merged_contained_empty_and_unreadable(tmp_path, monkeypatch):
    """Planted-fault & real-git test: approved+merged not counted, contained tip counted once under outer,
    empty-range review not counted, unreadable/half-finished/missing-SHA listed as unreadable."""
    monkeypatch.setattr(fr.subprocess, "run", _REAL_SUBPROCESS_RUN)
    repo, g, base, make_commit = _real_git_repo(tmp_path)

    # 1) Merged branch -> ancestor of mml1-2.0
    c_merged = make_commit(base, "br-merged", "m.txt", "m\n", "[tools] m7-merged20a r1: merged work")
    g("checkout", "-q", "mml1-2.0")
    g("merge", "--no-ff", "-q", "-m", "Merge br-merged", c_merged)

    # 2) Stacked unmerged branch: inner C1 (approved 10h ago) contained in outer C2 (approved 2h ago)
    c_inner = make_commit(base, "br-stack", "s1.txt", "s1\n", "[tools] m7-inner20a r1: inner")
    c_outer = make_commit(c_inner, "br-stack", "s2.txt", "s2\n", "[tools] m7-outer20a r1: outer")

    # 3) Independent unmerged branch C3 (approved 4h ago)
    c_other = make_commit(base, "br-other", "o.txt", "o\n", "[tools] m7-other20a r1: other")
    g("checkout", "-q", "mml1-2.0")

    rdir = tmp_path / "reviews"
    rdir.mkdir()
    p_merged = rdir / "m7-merged20a-r1-review.md"
    p_merged.write_text(f"# Review\n\nReviewed `{base}..{c_merged}`.\nVERDICT: APPROVE\n")
    p_inner = rdir / "m7-inner20a-r1-review.md"
    p_inner.write_text(f"# Review\n\nReviewed `{base}..{c_inner}`.\nVERDICT: APPROVE\n")
    p_outer = rdir / "m7-outer20a-r1-review.md"
    p_outer.write_text(f"# Review\n\nReviewed `{c_inner}..{c_outer}`.\nVERDICT: APPROVE\n")
    p_other = rdir / "m7-other20a-r1-review.md"
    p_other.write_text(f"# Review\n\nReviewed `{base}..{c_other}`.\nVERDICT: APPROVE\n")
    p_empty = rdir / "m7-empty20a-r1-review.md"
    p_empty.write_text(f"# Review\n\nReviewed `{c_other}..{c_other}` (empty: report only).\nVERDICT: APPROVE\n")
    p_half = rdir / "m7-half20a-r1-review.md"
    p_half.write_text(REAL_REVIEW_HALF_FINISHED)
    p_badsha = rdir / "m7-badsha20a-r1-review.md"
    p_badsha.write_text(f"# Review\n\nReviewed `{base}..deadbeef1234567890abcdef1234567890abcdef`.\nVERDICT: APPROVE\n")

    tasks = [
        review("rev-merged", "mml-m7-merged20a-r1", "approve", NOW - 12 * H, report=str(p_merged))[0],
        review("rev-inner", "mml-m7-inner20a-r1", "approve", NOW - 10 * H, report=str(p_inner))[0],
        review("rev-outer", "mml-m7-outer20a-r1", "approve", NOW - 2 * H, report=str(p_outer))[0],
        review("rev-other", "mml-m7-other20a-r1", "approve", NOW - 4 * H, report=str(p_other))[0],
        review("rev-empty", "mml-m7-empty20a-r1", "approve", NOW - 8 * H, report=str(p_empty))[0],
        review("rev-half", "mml-m7-half20a-r1", "approve", NOW - 3 * H, report=str(p_half))[0],
        review("rev-badsha", "mml-m7-badsha20a-r1", "approve", NOW - 3 * H, report=str(p_badsha))[0],
        review("rev-missing", "mml-m7-missing20a-r1", "approve", NOW - 3 * H, report=str(rdir / "nope.md"))[0],
    ]

    au, tip_map = fr.collect_approved_unmerged(str(repo), "mml1-2.0", tasks, [])
    assert len(au["outer"]) == 2
    by_task = {x["task"]: x for x in au["outer"]}
    assert set(by_task) == {"mml-m7-outer20a-r1", "mml-m7-other20a-r1"}
    assert by_task["mml-m7-outer20a-r1"]["contained"] == ["mml-m7-inner20a-r1"]
    assert by_task["mml-m7-outer20a-r1"]["since"] == NOW - 10 * H
    assert by_task["mml-m7-outer20a-r1"]["commits"] == 2
    assert by_task["mml-m7-other20a-r1"]["commits"] == 1
    assert au["commits"] == 3
    assert au["unmerged_commits_total"] == 3
    assert {u["review"] for u in au["unreadable"]} == {"rev-half", "rev-badsha", "rev-missing"}
    assert tip_map["rev-merged"] == c_merged

    f, alerts = run(data(tasks=tasks, approved_unmerged=au))
    assert f["approved_unmerged"]["count"] == 2
    assert f["approved_unmerged"]["oldest_task"] == "mml-m7-outer20a-r1"
    assert f["approved_unmerged"]["oldest_age"] == 10 * H
    assert f["approved_unmerged"]["unreadable_n"] == 3
    assert f["summary"]["unmerged_total"] == 3
    au_alerts = [a for a in alerts if a[0] == "approved_unmerged_hours"]
    assert len(au_alerts) == 1 and au_alerts[0][1] == "mml-m7-outer20a-r1"
    md = fr.render_md(f, alerts, NOW)
    assert "approved, unmerged: 2 tip(s), 3 commit(s), oldest mml-m7-outer20a-r1 (10h00m ago)" in md
    assert "contains mml-m7-inner20a-r1" in md
    assert "GAP: approved review rev-half" in md
    assert "GAP: approved review rev-badsha" in md
    assert "GAP: approved review rev-missing" in md


@pytest.mark.parametrize("age_h, limit_h, fires", [(6.0, 6, False), (6.01, 6, True), (5.0, 4, True)])
def test_approved_unmerged_threshold_boundary(age_h, limit_h, fires):
    au = {"outer": [{"review": "r1", "task": "mml-m7-foo-r1", "rev": "123456789", "full_rev": "1" * 40,
                     "finished": NOW - age_h * H, "since": NOW - age_h * H, "commits": 2, "contained": []}],
          "unreadable": [], "commits": 2, "unmerged_commits_total": 2}
    _, alerts = run(data(approved_unmerged=au), approved_unmerged_hours=limit_h)
    assert any(k == "approved_unmerged_hours" for k, _, _ in alerts) is fires


def test_approved_unmerged_git_child_failures_fail_closed(tmp_path, monkeypatch):
    rdir = tmp_path / "r"
    rdir.mkdir()
    rp = rdir / "r.md"
    rp.write_text("Reviewed `aaaaaaa..bbbbbbb`.\n")
    tasks = [review("r1", "mml-m7-x-r1", "approve", NOW - H, report=str(rp))[0]]

    def bad_rev_list(cmd, **kw):
        if "cat-file" in cmd:
            return 0, f"{'a' * 40} commit\n{'b' * 40} commit\n", ""
        if "rev-list" in cmd:
            return 128, "", "fatal"
        return 0, "", ""

    monkeypatch.setattr(fr, "_run", bad_rev_list)
    with pytest.raises(fr.CollectError, match="git rev-list"):
        fr.collect_approved_unmerged(str(tmp_path), "mml1-2.0", tasks, [])

    def bad_cat(cmd, **kw):
        if "rev-list" in cmd:
            return 0, "", ""
        if "cat-file" in cmd:
            return 1, "", "corrupt"
        return 0, "", ""

    monkeypatch.setattr(fr, "_run", bad_cat)
    with pytest.raises(fr.CollectError, match="git cat-file"):
        fr.collect_approved_unmerged(str(tmp_path), "mml1-2.0", tasks, [])


def test_parse_merge_log_real_lines_and_malformed():
    old_bad = "2026-10-31 01:58:19 merged lane4 d37f44d1c m7-stageasm37-r1 -> 5d2dc24a2 (old)"
    bad = "2026-12-24 12:09:10 merged lane8 NOTASHA"
    bad_ts = "2026-13-99 99:99:99 merged lane8 c3ba533816 as 636107f950 (MJS x)"
    entries, unparsed = fr.parse_merge_log("\n".join(REAL_MERGE_LOG_LINES + [old_bad, bad, bad_ts]))
    assert len(entries) == 3
    assert entries[0]["lane"] == "lane4" and entries[0]["merged_as"] == "f0d5203333"
    assert entries[1]["lane"] == "lane8" and entries[1]["merged_as"] == "636107f950"
    assert entries[2]["lane"] == "lane3" and entries[2]["merged_as"] == "afba9c2107"
    assert len(unparsed) == 3
    # With win0 set to 2026-12-24 00:00:00, pre-window legacy lines are skipped while in-window malformed & invalid timestamps fail closed
    win0 = time.mktime(time.strptime("2026-12-24 00:00:00", "%Y-%m-%d %H:%M:%S"))
    _, unparsed_win = fr.parse_merge_log("\n".join(REAL_MERGE_LOG_LINES + [old_bad, bad, bad_ts]), win0=win0)
    assert len(unparsed_win) == 2


def test_hand_merges_count_in_latency_without_doubling_service_tips(tmp_path, monkeypatch):
    monkeypatch.setattr(fr.subprocess, "run", _REAL_SUBPROCESS_RUN)
    repo, g, base, make_commit = _real_git_repo(tmp_path)
    orch = tmp_path / "orch"
    orch.mkdir()

    # Service-merged tip
    c_svc = make_commit(base, "br-svc", "svc.txt", "svc\n", "[tools] m7-svc20a r1: svc")
    g("checkout", "-q", "mml1-2.0")
    g("merge", "--no-ff", "-q", "-m", "Merge lane4 at " + c_svc, c_svc)
    m_svc = g("rev-parse", "HEAD")

    # Hand-merged tip (no Servbot tip)
    c_hand = make_commit(base, "br-hand", "hand.txt", "hand\n", "[tools] m7-hand20a r1: hand")
    g("checkout", "-q", "mml1-2.0")
    g("merge", "--no-ff", "-q", "-m", "Merge lane8 at " + c_hand, c_hand)
    m_hand = g("rev-parse", "HEAD")

    t_svc_ts = NOW - 4 * H
    t_hand_ts = NOW - 2 * H
    svc_str = time.strftime("%Y-%m-%d %H:%M:%S", time.localtime(t_svc_ts))
    hand_str = time.strftime("%Y-%m-%d %H:%M:%S", time.localtime(t_hand_ts))
    (orch / "merge.log").write_text(
        f"{svc_str} merged lane4 {c_svc} as {m_svc[:10]} (make check + pc-check; push at next gate) (MJS 261224-1)\n"
        f"{hand_str} merged lane8 {c_hand} as {m_hand[:10]} (batch of 2 at {m_hand[:10]}; make check) (MJS 261224-2)\n"
        f"{hand_str} merged lane9 BROKEN_LINE\n"
    )

    tasks = [
        task("mml-m7-svc20a-r1", lane="lane4", finished=t_svc_ts - 1800),
        task("mml-m7-hand20a-r1", lane="lane8", finished=t_hand_ts - 3600),
    ]
    tips = [{"id": "t1301", "lane": "lane4", "state": "merged", "rev": c_svc, "merged_as": m_svc[:10],
             "closed": t_svc_ts, "tasks": ["mml-m7-svc20a-r1"], "fixes": []}]

    hand, unparsed, err = fr.collect_hand_merges(str(repo), orch, tasks, tips, {}, NOW - 24 * H)
    assert err is None
    assert len(hand) == 1 and hand[0]["lane"] == "lane8" and hand[0]["tasks"] == ["mml-m7-hand20a-r1"]
    assert len(unparsed) == 1

    f, _ = run(data(tasks=tasks, tips=tips, tip_merge_ts={"t1301": t_svc_ts},
                    hand_merges=hand, merge_log_unparsed=unparsed))
    assert len(f["latency"]["tips"]) == 2
    assert f["latency"]["median"] == pytest.approx(2700.0, abs=1.0)
    assert f["latency"]["worst"] == pytest.approx(3600.0, abs=1.0)
    assert f["latency"]["complete"] is False  # malformed line recorded as unknown GAP
    assert any("merge.log:3" in u["tip"] for u in f["latency"]["unknown"])


def test_parse_mjs_hosts_and_waits_valid_and_refused():
    hosts = fr.parse_mjs_hosts(REAL_MJS_HOSTS)
    assert hosts == {"free": 163, "used": 44, "total": 207}
    # Offline/draining hosts are accepted states that contribute 0 free slots
    mixed = "HOST STATE RUNTIME SLOTS MEM\nh1 online docker 2/8 0/1G\nh2 offline docker 0/8 0/1G\nh3 draining podman 1/4 0/1G\n"
    assert fr.parse_mjs_hosts(mixed) == {"free": 6, "used": 2, "total": 8}
    for bad in ("", "no header here\n", "HOST STATE RUNTIME SLOTS\n",
                "HOST STATE RUNTIME SLOTS\nh1 mystery docker 0/8\n",
                "HOST STATE RUNTIME SLOTS\nh1 online docker 9/8\n",
                "HOST STATE RUNTIME SLOTS\nh1 online docker bad\n"):
        assert fr.parse_mjs_hosts(bad) is None

    waits_json = json.dumps([
        {"id": "j1", "state": "done", "submitted": 100.0, "started": 160.0},
        {"id": "j2", "state": "running", "submitted": 200.0, "started": 320.0},
        {"id": "j3", "state": "queued", "submitted": 300.0, "started": None},
    ])
    assert fr.parse_mjs_waits(waits_json) == {"wait_median": 90.0, "jobs": 2, "queued": 1}
    for bad_j in ("", "not json", "{}", "[123]", json.dumps([{"submitted": 200, "started": 100}]),
                  json.dumps([{"submitted": True, "started": 10}])):
        assert fr.parse_mjs_waits(bad_j) is None


def test_mjs_load_beside_starved_coder_and_unread_on_failure(monkeypatch):
    def fake_ok(cmd, **kw):
        if cmd[:2] == ["mjs", "hosts"]:
            return 0, REAL_MJS_HOSTS, ""
        if cmd[:2] == ["mjs", "ls"]:
            return 0, json.dumps([{"state": "done", "submitted": 100.0, "started": 160.0}]), ""
        return 1, "", "unexpected"

    monkeypatch.setattr(fr, "_run", fake_ok)
    mjs = fr.collect_mjs_load()
    assert fr.fmt_mjs_load(mjs) == "MJS: wait median 1m (1 jobs), 163/207 slots free"

    f, alerts = run(data(coders=CODERS[:1], mjs_load=mjs))
    text = next(t for k, _, t in alerts if k == "coder_starved_minutes")
    assert "MJS: wait median 1m (1 jobs), 163/207 slots free" in text
    assert "MJS: wait median 1m (1 jobs), 163/207 slots free" in fr.render_md(f, alerts, NOW)

    # MJS completely down / raising CollectError -> report still runs, prints MJS: unread
    def fake_down(cmd, **kw):
        raise fr.CollectError("cannot run mjs: not found")

    monkeypatch.setattr(fr, "_run", fake_down)
    unread = fr.collect_mjs_load()
    assert fr.fmt_mjs_load(unread) == "MJS: unread (cannot run mjs: not found)"
    _, alerts_unread = run(data(coders=CODERS[:1], mjs_load=unread))
    text_u = next(t for k, _, t in alerts_unread if k == "coder_starved_minutes")
    assert "MJS: unread (cannot run mjs: not found)" in text_u


@pytest.mark.parametrize("age", [1200, 1201, None])
def test_previous_report_age_before_collection(env, monkeypatch, age):
    assert fr.main(env["argv"]) == 0
    path = env["orch"] / "flow-report.md"
    if age is None:
        path.unlink()
    else:
        os.utime(path, (NOW - age, NOW - age))

    def fail(*args):
        raise fr.CollectError("git unavailable")

    monkeypatch.setattr(fr, "collect", fail)
    assert fr.main(env["argv"] + ["--notify-agent", "fable"]) == 2
    prompts = [c[4] for c in env["calls"]]
    assert len(prompts) == (1 if age == 1200 else 2)
    assert "ALERT flow_failed" in prompts[-1] and "git unavailable" in prompts[-1]
    if age != 1200:
        assert "ALERT flow_stale" in prompts[0]


def test_unread_preserves_episodes_until_recovery(env, capsys):
    env["state"]["data"] = behind()
    assert fr.main(env["argv"]) == 1
    before = (env["orch"] / "flow.db").read_bytes()
    env["state"]["data"] = data(unread={"tasks": "servbot ls failed (7)"})
    assert fr.main(at(env, NOW + H)) == 1
    assert (env["orch"] / "flow.db").read_bytes() == before
    env["state"]["data"] = behind()
    assert fr.main(at(env, NOW + 2*H)) == 0
    env["state"]["data"] = data()
    assert fr.main(at(env, NOW + 3*H)) == 0
    assert rows(env, "SELECT kind, time FROM alert_events ORDER BY id") == [("new", NOW), ("cleared", NOW + 3*H)]


def _pid_alive(pid):
    # killpg waits for no one. The leader may be reaped before its child
    # exits, and kill(pid, 0) also succeeds for an unreaped zombie.
    try:
        fd = os.pidfd_open(pid)
    except ProcessLookupError:
        return False
    try:
        poller = select.poll()
        poller.register(fd, select.POLLIN)
        events = poller.poll(1000)
        return not any(flags & select.POLLIN for _, flags in events)
    finally:
        os.close(fd)


def test_pid_alive_distinguishes_exit_before_reaping():
    with subprocess.Popen(["true"]) as child:
        # Observe exit without reaping. The old signal-zero probe still
        # finds this PID even though the process cannot execute any more.
        os.waitid(os.P_PID, child.pid, os.WEXITED | os.WNOWAIT)
        os.kill(child.pid, 0)
        assert not _pid_alive(child.pid)
    assert child.returncode == 0


def test_pid_alive_rejects_survivor():
    with subprocess.Popen(["sleep", "30"]) as child:
        try:
            assert _pid_alive(child.pid)
            assert child.poll() is None
        finally:
            child.kill()
    assert not _pid_alive(child.pid)


def _write_fake_bin(bindir, name, body):
    p = bindir / name
    p.write_text(body)
    p.chmod(0o755)
    return p


def test_mjs_load_delayed_answers_within_shared_2s_budget(tmp_path, monkeypatch):
    """Reviewer's 1.2 s probe: two delayed MJS queries run side by side under ONE 2.0 s budget and both succeed."""
    assert fr.MJS_TIMEOUT_S == 2.0
    monkeypatch.setattr(fr.subprocess, "run", _REAL_SUBPROCESS_RUN)
    bindir = tmp_path / "bin"
    bindir.mkdir()
    waits_json = json.dumps([{"state": "done", "submitted": 100.0, "started": 160.0}])
    _write_fake_bin(
        bindir,
        "mjs",
        "#!/usr/bin/env python3\n"
        "import sys, time\n"
        "time.sleep(1.2)\n"
        "if len(sys.argv) > 1 and sys.argv[1] == 'hosts':\n"
        f"    sys.stdout.write({REAL_MJS_HOSTS!r})\n"
        "elif len(sys.argv) > 1 and sys.argv[1] == 'ls':\n"
        f"    sys.stdout.write({waits_json!r})\n"
        "else:\n"
        "    sys.exit(1)\n",
    )
    monkeypatch.setenv("PATH", f"{bindir}:{os.environ.get('PATH', '')}")
    t0 = time.monotonic()
    mjs = fr.collect_mjs_load()
    elapsed = time.monotonic() - t0
    assert elapsed < 2.0, f"expected < 2.0s, took {elapsed:.3f}s"
    assert mjs["slots"] == {"free": 163, "used": 44, "total": 207}
    assert mjs["wait_median"] == 60.0 and mjs["jobs"] == 1
    assert "slots_error" not in mjs and "waits_error" not in mjs
    assert fr.fmt_mjs_load(mjs) == "MJS: wait median 1m (1 jobs), 163/207 slots free"


@pytest.mark.parametrize("mode", ["hosts_only", "ls_only", "both_dead"])
def test_mjs_load_one_answers_one_dead_and_both_dead(tmp_path, monkeypatch, mode):
    """Silent MJS child (including a grandchild sleep) is bounded by the shared deadline, reported with reason, and killed."""
    monkeypatch.setattr(fr.subprocess, "run", _REAL_SUBPROCESS_RUN)
    bindir = tmp_path / "bin"
    bindir.mkdir()
    pids_dir = tmp_path / "pids"
    pids_dir.mkdir()
    waits_json = json.dumps([{"state": "done", "submitted": 100.0, "started": 160.0}])
    _write_fake_bin(
        bindir,
        "mjs",
        "#!/usr/bin/env python3\n"
        "import os, subprocess, sys, time\n"
        "sub = sys.argv[1] if len(sys.argv) > 1 else ''\n"
        f"mode = {mode!r}\n"
        "def hang():\n"
        "    child = subprocess.Popen(['sleep', '30'])\n"
        f"    target = {str(pids_dir)!r} + f'/{{sub}}.txt'\n"
        "    tmp = target + '.tmp'\n"
        "    with open(tmp, 'w') as fh:\n"
        "        fh.write(f'{os.getpid()}\\n{child.pid}\\n')\n"
        "        fh.flush()\n"
        "    os.replace(tmp, target)\n"
        "    time.sleep(30)\n"
        "if sub == 'hosts':\n"
        "    if mode == 'hosts_only':\n"
        f"        sys.stdout.write({REAL_MJS_HOSTS!r})\n"
        "    else:\n"
        "        hang()\n"
        "elif sub == 'ls':\n"
        "    if mode == 'ls_only':\n"
        f"        sys.stdout.write({waits_json!r})\n"
        "    else:\n"
        "        hang()\n"
        "else:\n"
        "    sys.exit(1)\n",
    )
    monkeypatch.setenv("PATH", f"{bindir}:{os.environ.get('PATH', '')}")
    t0 = time.monotonic()
    mjs = fr.collect_mjs_load(timeout=0.8)
    elapsed = time.monotonic() - t0
    assert elapsed < 5.0, f"expected bounded completion, took {elapsed:.3f}s"

    pids = [int(x) for p in sorted(pids_dir.glob("*.txt")) for x in p.read_text().split() if x.strip()]
    # Each stalled query must have started both the client and its sleep.
    expected = 4 if mode == "both_dead" else 2
    assert len(pids) == len(set(pids)) == expected, (mode, pids)
    # Wait on each process's pidfd exit event with a generous guard instead of a short fixed window.
    deadline = time.monotonic() + 10.0
    for pid in pids:
        try:
            fd = os.pidfd_open(pid)
        except ProcessLookupError:
            continue
        try:
            rem_ms = max(0, int((deadline - time.monotonic()) * 1000))
            poller = select.poll()
            poller.register(fd, select.POLLIN)
            events = poller.poll(rem_ms)
            assert any(flags & select.POLLIN for _, flags in events), f"child pid {pid} survived timeout"
        finally:
            os.close(fd)

    if mode == "hosts_only":
        assert mjs["slots"] == {"free": 163, "used": 44, "total": 207}
        assert mjs["jobs"] is None and mjs["waits_error"] == "timed out"
        assert fr.fmt_mjs_load(mjs) == "MJS: wait median unread (timed out), 163/207 slots free"
    elif mode == "ls_only":
        assert mjs["slots"] is None and mjs["slots_error"] == "timed out"
        assert mjs["jobs"] == 1 and mjs["wait_median"] == 60.0
        assert fr.fmt_mjs_load(mjs) == "MJS: wait median 1m (1 jobs), slots unread (timed out)"
    else:
        assert mjs["slots"] is None and mjs["jobs"] is None
        assert mjs["slots_error"] == "timed out" and mjs["waits_error"] == "timed out"
        assert fr.fmt_mjs_load(mjs) == "MJS: unread (timed out)"
        # Report still renders as usual with the unread reason
        f, alerts = run(data(coders=CODERS[:1], mjs_load=mjs))
        assert "MJS: unread (timed out)" in fr.render_md(f, alerts, NOW)


@pytest.mark.parametrize("hang_on", ["ls", "tip", "job"])
@pytest.mark.parametrize("failure", ["timeout", "exit"])
def test_servbot_gap_through_main_and_child_reaped(tmp_path, monkeypatch, capsys, hang_on, failure):
    """Real Popen, timeout and process-group cleanup. Only the chosen query fails."""
    assert fr.SERVBOT_TIMEOUT_S == {"tasks": 20, "tips": 20, "jobs": 20}
    monkeypatch.setattr(fr.subprocess, "run", _REAL_SUBPROCESS_RUN)
    name = {"ls": "tasks", "tip": "tips", "job": "jobs"}[hang_on]
    monkeypatch.setitem(fr.SERVBOT_TIMEOUT_S, name, 0.6)
    repo, orch = tmp_path / "repo", tmp_path / "orch"
    repo.mkdir()
    orch.mkdir()
    bindir = tmp_path / "bin"
    bindir.mkdir()
    (repo / "config").mkdir()
    (repo / "config/servbot.yaml").write_text("panes: {}")
    for binary in ("git", "mjs"):
        _write_fake_bin(bindir, binary, "#!/bin/sh\nexit 0\n")
    prompts = tmp_path / "prompts"
    _write_fake_bin(bindir, "herdr", f'#!/bin/sh\necho "$@" >> "{prompts}"\n')
    (orch / "gate1.log").write_text("GATE60 FAILED")
    (orch / "gate2.log").write_text("GATE60 FAILED")
    pids_file = tmp_path / "servbot_pids.txt"
    _write_fake_bin(
        bindir,
        "servbot",
        "#!/usr/bin/env python3\n"
        "import os, subprocess, sys, time\n"
        "sub = sys.argv[1] if len(sys.argv) > 1 else ''\n"
        f"if sub == {hang_on!r}:\n"
        f"    if {failure!r} == 'exit': sys.exit(7)\n"
        "    child = subprocess.Popen(['sleep', '30'])\n"
        f"    with open({str(pids_file)!r}, 'a') as fh:\n"
        "        fh.write(f'{os.getpid()}\\n{child.pid}\\n')\n"
        "        fh.flush()\n"
        "    time.sleep(30)\n"
        "sys.stdout.write('[]\\n')\n",
    )
    monkeypatch.setenv("PATH", f"{bindir}:{os.environ.get('PATH', '')}")
    t0 = time.monotonic()
    rc = fr.main(["--repo", str(repo), "--orch-dir", str(orch), "--notify-agent", "fable", "--now", str(NOW)])
    elapsed = time.monotonic() - t0
    assert rc == 1, capsys.readouterr()
    assert elapsed < 5, f"expected bounded completion, took {elapsed:.3f}s"
    md = (orch / "flow-report.md").read_text()
    assert f"{name} unread" in md and "## 6. Push and gate" in md
    assert ("timed out" if failure == "timeout" else "failed (7)") in md
    assert md.count("ALERT servbot_unread") == 1
    sent = prompts.read_text()
    assert "agent prompt fable" in sent and f"ALERT servbot_unread {name}" in sent
    assert "ALERT gates_failed_in_a_row gate" in sent
    if failure == "exit":
        return
    pids = [int(x) for x in pids_file.read_text().split() if x.strip()]
    assert len(pids) == 2
    for pid in pids:
        assert not _pid_alive(pid), f"servbot pid {pid} survived timeout"


def test_all_other_external_commands_have_finite_timeouts(tmp_path, monkeypatch, capsys):
    """Every outside program flowreport invokes (git, herdr, watchdog, bare _run) has a finite timeout and kills silent children."""
    assert fr.GIT_TIMEOUT_S > 0 and fr.HERDR_TIMEOUT_S > 0 and fr.DEFAULT_CMD_TIMEOUT_S > 0
    seen = []

    def spy_run(cmd, **kw):
        seen.append((list(cmd), kw.get("timeout")))
        if cmd[:2] == ["git", "worktree"]:
            return subprocess.CompletedProcess(cmd, 0, f"worktree {tmp_path}\n", "")
        return subprocess.CompletedProcess(cmd, 0, "[]", "")

    monkeypatch.setattr(fr.subprocess, "run", spy_run)
    fr._run(["echo", "hi"])
    fr._json_cmd(["servbot", "ls"], "servbot ls")
    fr._git(tmp_path, "status")
    fr._git_stdin(tmp_path, "abc\n", "cat-file", "--batch-check")
    fr.main_checkout()
    fr.notify("mml-orchestrator", ["ALERT test"], tmp_path / "flow-report.md")
    assert all(isinstance(t, (int, float)) and t > 0 for _, t in seen), f"missing timeout in {seen!r}"

    # Real silent child tests for git (main_checkout) and herdr (notify)
    monkeypatch.setattr(fr.subprocess, "run", _REAL_SUBPROCESS_RUN)
    monkeypatch.setattr(fr, "GIT_TIMEOUT_S", 0.3)
    monkeypatch.setattr(fr, "HERDR_TIMEOUT_S", 0.3)
    bindir = tmp_path / "bin"
    bindir.mkdir()
    pids_file = tmp_path / "other_pids.txt"
    for prog in ("git", "herdr"):
        _write_fake_bin(
            bindir,
            prog,
            "#!/usr/bin/env python3\n"
            "import os, sys, time\n"
            f"with open({str(pids_file)!r}, 'a') as fh:\n"
            "    fh.write(f'{os.getpid()}\\n')\n"
            "    fh.flush()\n"
            "time.sleep(30)\n",
        )
    monkeypatch.setenv("PATH", f"{bindir}:{os.environ.get('PATH', '')}")

    with pytest.raises(fr.CollectError, match=r"git worktree list.*timed out"):
        fr.main_checkout()
    fr.notify("mml-orchestrator", ["ALERT test"], tmp_path / "flow-report.md")
    assert "herdr agent prompt mml-orchestrator failed" in capsys.readouterr().err

    pids = [int(x) for x in pids_file.read_text().split() if x.strip()]
    assert len(pids) == 2
    for pid in pids:
        assert not _pid_alive(pid), f"pid {pid} survived timeout"


def test_carried_findings_bullet_ruling_clears_review_changes_unhandled():
    """Real line 652 from .team/orch/carried-findings.md clears stepnames20a-r2; negations, wrong attempts and pre-review
    timestamps must not clear."""
    # 2026-12-24 09:50 local -> review finished; 12-24 10:02 local -> bullet ruling
    rev_fin = time.mktime(time.strptime("2026-12-24 09:50", "%Y-%m-%d %H:%M"))
    now_t = rev_fin + 12 * H
    r_step = review("mml-m7-stepnames20a-r2-review", "mml-m7-stepnames20a-r2", "changes", rev_fin)[0]
    r_step1 = review("mml-m7-stepnames20a-r1-review", "mml-m7-stepnames20a-r1", "changes", rev_fin)[0]
    r_gate = review("mml-m7-gatesteps20a-r1-review", "mml-m7-gatesteps20a-r1", "changes", rev_fin - 5 * H)[0]
    r_neg = review("mml-m7-open20a-r1-review", "mml-m7-open20a-r1", "changes", rev_fin)[0]
    r_early = review("mml-m7-early20a-r1-review", "mml-m7-early20a-r1", "changes", rev_fin + 2 * H)[0]
    line_652 = (
        "- 12-24 10:02 stepnames20a-r2 CHANGES, ruled by the orchestrator: CARRY AND MERGE "
        "(tip 64b12f39b9f92bdbe8842ccfdbf0552e5c6c1065). P2: tools/checksummary.py:849...\n"
        "- 12-24 05:28 gatesteps20a CHANGES (1 P2, own tools, found by reading), RULED a carry\n"
        "- 12-24 10:02 open20a CHANGES, not carried, needs fix round\n"
        "- 12-24 10:02 early20a CHANGES, ruled by the orchestrator: CARRY AND MERGE\n"
    )
    tasks = [r_step, r_step1, r_gate, r_neg, r_early]
    carried = fr.carried_reviews(tasks, line_652, {})
    assert carried == {"mml-m7-stepnames20a-r2-review", "mml-m7-gatesteps20a-r1-review"}
    unhandled = fr.unhandled_reviews(tasks, [], now_t, 20, 24, carried)
    assert {r["id"] for r in unhandled} == {"mml-m7-stepnames20a-r1-review", "mml-m7-open20a-r1-review", "mml-m7-early20a-r1-review"}


def test_approved_unmerged_short_sha_branch_merges_skips_git(tmp_path, monkeypatch):
    """Servbot stores 9-char `merged_as`/`rev` SHAs; prefix matching against full 40-char `branch_merges` (merge commits
    and their parents) skips already-merged tips without invoking git."""
    m1 = "a" * 40
    p2 = "b" * 40
    tasks = [
        {"id": "rev-1", "role": "review", "state": "done", "of": "t1", "note": "VERDICT: APPROVE",
         "finished": NOW - 2 * H, "report": str(tmp_path / "missing1.md")},
        {"id": "rev-2", "role": "review", "state": "done", "of": "t2", "note": "VERDICT: APPROVE",
         "finished": NOW - H, "report": str(tmp_path / "missing2.md")},
    ]
    tips = [
        {"id": "tip1", "state": "merged", "merged_as": m1[:9], "rev": "c" * 9,
         "reviews": [{"review": "rev-1"}], "contained_reviews": []},
        {"id": "tip2", "state": "merged", "merged_as": None, "rev": p2[:9],
         "reviews": [{"review": "rev-2"}], "contained_reviews": []},
    ]
    calls = []
    monkeypatch.setattr(fr, "_git_stdin", lambda *a, **kw: (calls.append(a), (0, ""))[1])
    au, _ = fr.collect_approved_unmerged(str(tmp_path), "mml1-2.0", tasks, tips, branch_merges={m1, p2})
    assert au == {"outer": [], "via": [], "acknowledged": [], "unreadable": [], "commits": 0, "unmerged_commits_total": 0}
    assert calls == []


def test_unread_twins():
    """Remove random subsets of the three histories. Push and gate must agree on every pass."""
    import random
    rng = random.Random(1227)
    for n in range(80):
        d = stalled_tip()
        d.update(ahead=rng.randrange(5), last_push=NOW - rng.randrange(24) * H,
                 gates=[{"n": i, "mtime": NOW - i, "last": rng.choice(["GATE60 FAILED", "GATE60 GREEN"])}
                        for i in range(3)])
        full, alerts = run(d)
        gaps = {k: "failed" for k in ("tasks", "tips", "jobs") if rng.randrange(2)}
        degraded = dict(d, unread=gaps, **{k: [] for k in gaps})
        f, a = run(degraded)
        assert f["push_gate"] == full["push_gate"], (n, gaps)
        independent = {"origin_behind_hours", "gates_failed_in_a_row"}
        assert [x for x in a if x[0] in independent] == [x for x in alerts if x[0] in independent], (n, gaps)
        assert {s for k, s, _ in a if k == "servbot_unread"} == set(gaps), (n, gaps)
        assert any(k == "tip_ready_minutes" for k, _, _ in a) == (not gaps), (n, gaps)


def test_parked_starvation_needs_jobs():
    d = data(coders=CODERS[:1], agent_states={"mml-coder2": agent_rec(CODERS[0])},
             unread={"jobs": "timeout"})
    assert starved(run(d)[1]) == [("coder_starved_minutes", "mml-coder2")]
    d["tasks"] = [coder_task("p", lane="decomp", state="parked", started=NOW - 3 * H)]
    assert not starved(run(d)[1])


# ---- m7-flowpicked20a: cherry-pick, patch-id, claim-only, rebuild-map, unmerged-ack, via BRANCH -----------------------------

def test_approved_unmerged_rule1_mml10_cherry_pick_patch_id_claim_and_own_range(tmp_path, monkeypatch):
    """Rule 1 + planted faults: mml1-1.0 ancestry, cherry-pick -x, same subject+patch-id, claim-only commits,
    and own base..tip range count as merged; nearest negative cases and a planted unmerged commit still alert."""
    monkeypatch.setattr(fr.subprocess, "run", _REAL_SUBPROCESS_RUN)
    repo, g, base, make_commit = _real_git_repo(tmp_path)

    # 1) Commit only in mml1-1.0 (not in mml1-2.0) -> merged; commit in higher version mml1-3.0 -> stays unmerged
    c_10 = make_commit(base, "mml1-1.0", "f10.txt", "1.0\n", "[tools] m7-in10-r1: in 1.0")
    c_30 = make_commit(base, "mml1-3.0", "f30.txt", "3.0\n", "[tools] m7-in30-r1: in 3.0")
    g("checkout", "-q", "mml1-2.0")

    # 2) Cherry-picked commit (-x line in mml1-2.0, conflict-resolved patch so only -x matches, not patch-id) -> merged
    c_cp_src = make_commit(base, "br-cp", "cp.txt", "cp\n", "[tools] m7-cp20a r1: picked work")
    g("checkout", "-q", "mml1-2.0")
    (repo / "cp.txt").write_text("cp resolved\n")
    g("add", "cp.txt")
    g("commit", "-q", "-m", f"[tools] m7-cp20a r1: picked work\n\n(cherry picked from commit {c_cp_src})")

    # 3) Same subject + same patch-id (re-applied without -x) -> merged
    c_pid_src = make_commit(base, "br-pid", "pid.txt", "pid\n", "[tools] m7-pid20a r1: same patch")
    g("checkout", "-q", "mml1-2.0")
    g("cherry-pick", c_pid_src)

    # 3b) Same subject + same non-claims patch-id (bundled docs/claims.md dropped when picked) -> merged
    g("checkout", "-q", "-B", "br-pid-claim", base)
    (repo / "docs").mkdir(exist_ok=True)
    (repo / "docs" / "claims.md").write_text("| l | s | released |\n")
    (repo / "docs" / "note.md").write_text("picked doc\n")
    g("add", "docs/claims.md", "docs/note.md")
    g("commit", "-q", "-m", "[docs] m7-pidclaim20a r1: doc plus claim")
    c_pid_claim = g("rev-parse", "HEAD")
    g("checkout", "-q", "mml1-2.0")
    (repo / "docs").mkdir(exist_ok=True)
    (repo / "docs" / "note.md").write_text("picked doc\n")
    g("add", "docs/note.md")
    g("commit", "-q", "-m", "[docs] m7-pidclaim20a r1: doc plus claim")

    # 4) Planted fault: same subject, DIFFERENT patch -> MUST stay unmerged
    c_diffpatch = make_commit(base, "br-diffpatch", "dp.txt", "version-A\n", "[tools] m7-dp20a r1: same subject")
    g("checkout", "-q", "mml1-2.0")
    (repo / "dp.txt").write_text("version-B\n")
    g("add", "dp.txt")
    g("commit", "-q", "-m", "[tools] m7-dp20a r1: same subject")

    # 5) Planted fault: DIFFERENT subject, same patch -> MUST stay unmerged
    c_diffsubj = make_commit(base, "br-diffsubj", "ds.txt", "same-body\n", "[tools] m7-ds20a r1: orig subject")
    g("checkout", "-q", "mml1-2.0")
    (repo / "ds.txt").write_text("same-body\n")
    g("add", "ds.txt")
    g("commit", "-q", "-m", "[tools] m7-ds20a r1: altered subject")

    # 6) Claim-only commits ([docs], only docs/claims.md) stacked on an unrelated unmerged commit -> merged
    c_below = make_commit(base, "br-claim", "unrelated.txt", "other\n", "[tools] other task below")
    c_claim1 = make_commit(c_below, "br-claim", "docs/claims.md", "| l | s | live |\n", "[docs] m7-claim20a r1: claim")
    c_claim2 = make_commit(c_claim1, "br-claim", "docs/claims.md", "| l | s | released |\n", "[docs] m7-claim20a r1: release")

    # 7) Planted fault: [docs] touching docs/claims.md AND another file -> MUST stay unmerged
    g("checkout", "-q", "-B", "br-claim-plus", base)
    (repo / "docs").mkdir(exist_ok=True)
    (repo / "docs" / "claims.md").write_text("| l | s | live |\n")
    (repo / "docs" / "extra.md").write_text("real doc\n")
    g("add", "docs/claims.md", "docs/extra.md")
    g("commit", "-q", "-m", "[docs] m7-claimplus20a r1: claim plus doc")
    c_claim_plus = g("rev-parse", "HEAD")

    # 8) Non-[docs] commit touching ONLY docs/claims.md -> NOT unmerged work (m7-neonsmall20g);
    #    nearest case that still counts: touching docs/claims.md AND another file
    c_tools_claim = make_commit(base, "br-tools-claim", "docs/claims.md", "| t | s | live |\n",
                                "[claims] m7-toolsclaim20a r1: claim-only without docs prefix")
    g("checkout", "-q", "-B", "br-tools-claim-plus", base)
    (repo / "docs").mkdir(exist_ok=True)
    (repo / "docs" / "claims.md").write_text("| t | s | live |\n")
    (repo / "extra.txt").write_text("code\n")
    g("add", "docs/claims.md", "extra.txt")
    g("commit", "-q", "-m", "[tools] m7-toolsclaimplus20a r1: claim plus code")
    c_tools_claim_plus = g("rev-parse", "HEAD")

    # 9) Stacked inner (unmerged) + outer (cherry-picked): outer being picked MUST NOT hide inner!
    c_stack_in = make_commit(base, "br-stack-hide", "in.txt", "inner\n", "[tools] m7-stackin20a r1: inner unmerged")
    c_stack_out = make_commit(c_stack_in, "br-stack-hide", "out.txt", "outer\n", "[tools] m7-stackout20a r1: outer picked")
    g("checkout", "-q", "mml1-2.0")
    g("cherry-pick", "-x", c_stack_out)

    rdir = tmp_path / "reviews"
    rdir.mkdir()

    def mk_rev(name, b, t):
        p = rdir / f"{name}.md"
        p.write_text(f"# Review\n\nReviewed `{b}..{t}`.\nVERDICT: APPROVE\n")
        return review(f"{name}-rev", name, "approve", NOW - 10 * H, report=str(p))[0]

    tasks = [
        mk_rev("mml-m7-in10-r1", base, c_10),
        mk_rev("mml-m7-in30-r1", base, c_30),
        mk_rev("mml-m7-cp20a-r1", base, c_cp_src),
        mk_rev("mml-m7-pid20a-r1", base, c_pid_src),
        mk_rev("mml-m7-pidclaim20a-r1", base, c_pid_claim),
        mk_rev("mml-m7-dp20a-r1", base, c_diffpatch),
        mk_rev("mml-m7-ds20a-r1", base, c_diffsubj),
        mk_rev("mml-m7-claim20a-r1", c_below, c_claim2),
        mk_rev("mml-m7-claimplus20a-r1", base, c_claim_plus),
        mk_rev("mml-m7-toolsclaim20a-r1", base, c_tools_claim),
        mk_rev("mml-m7-toolsclaimplus20a-r1", base, c_tools_claim_plus),
        mk_rev("mml-m7-stackin20a-r1", base, c_stack_in),
        mk_rev("mml-m7-stackout20a-r1", c_stack_in, c_stack_out),
    ]

    au, _ = fr.collect_approved_unmerged(str(repo), "mml1-2.0", tasks, [])
    found = {x["task"] for x in au["outer"]}
    assert found == {
        "mml-m7-in30-r1",
        "mml-m7-dp20a-r1",
        "mml-m7-ds20a-r1",
        "mml-m7-claimplus20a-r1",
        "mml-m7-toolsclaimplus20a-r1",
        "mml-m7-stackin20a-r1",
    }
    assert all(x["commits"] == 1 for x in au["outer"])
    assert au["commits"] == 6


def test_approved_unmerged_rule2_rebuild_map_and_ack(tmp_path, monkeypatch):
    """Rule 2 + Contract (a)/(b)/(e): rebuild-map pairs, transitive chains, squash ranges (only when target is merged),
    unmerged-ack.txt exact (task, sha) matching, ack never hides inner task, malformed/unreadable files fail closed."""
    monkeypatch.setattr(fr.subprocess, "run", _REAL_SUBPROCESS_RUN)
    repo, g, base, make_commit = _real_git_repo(tmp_path)
    orch = tmp_path / "orch"
    orch.mkdir()

    # Merged target commits in mml1-2.0
    c_new_pair = make_commit(base, "mml1-2.0", "rm1.txt", "new1\n", "[tools] rebuilt pair")
    c_new_sq = make_commit(c_new_pair, "mml1-2.0", "rm2.txt", "new2\n", "[tools] squashed")

    # Old unmerged commits mapped to merged targets
    c_old_pair = make_commit(base, "br-rm-pair", "rm1.txt", "old1\n", "[tools] old pair")
    c_old_mid = make_commit(base, "br-rm-mid", "rm_mid.txt", "mid\n", "[tools] mid")
    c_old_sq1 = make_commit(base, "br-rm-sq", "sq1.txt", "sq1\n", "[tools] sq1")
    c_old_sq2 = make_commit(c_old_sq1, "br-rm-sq", "sq2.txt", "sq2\n", "[tools] sq2")

    # Planted fault: rebuild-map target NOT in mml1-2.0 -> MUST stay unmerged
    c_unmerged_target = make_commit(base, "br-unm-tgt", "u.txt", "u\n", "[tools] unmerged target")
    c_old_bad = make_commit(base, "br-rm-bad", "u.txt", "old-u\n", "[tools] old pointing to unmerged")

    # Stacked ack test: inner unacked + outer acked -> outer acked, inner STILL alerts
    c_inner = make_commit(base, "br-ack-stack", "ai.txt", "inner\n", "[tools] inner unacked")
    c_outer = make_commit(c_inner, "br-ack-stack", "ao.txt", "outer\n", "[tools] outer acked")

    # Ack identity test: wrong SHA and wrong task name must NOT acknowledge
    c_wrong_sha = make_commit(base, "br-ack-sha", "ws.txt", "ws\n", "[tools] new commit")

    g("checkout", "-q", "mml1-2.0")

    (orch / "rebuild-map-good.txt").write_text(
        f"# test rebuild (SR7-Q1 (b)): old -> new; squash of {c_old_sq1}..{c_old_sq2} = {c_new_sq}\n"
        f"old tip {c_old_pair[:10]} -> new tip {c_new_pair[:10]}; rewritten 2\n"
        f"{c_old_pair} {c_old_mid}\n"
        f"{c_old_mid} SQUASHED-into-{c_new_pair}\n"
        f"{c_old_bad[:10]} {c_unmerged_target[:10]}\n"
        "wrote refs/rebuild/test\n"
        "tree identical: yes; 10 commits reachable (old 10)\n"
    )
    (orch / "unmerged-ack.txt").write_text(
        "# comment line\n"
        f"mml-m7-outerack-r1 {c_outer[:10]} intentionally superseded by later rewrite\n"
        f"mml-m7-wrongsha-r1 deadbeef00 older tip only\n"
        f"mml-m7-othername-r1 {c_wrong_sha[:10]} wrong task name\n"
    )

    rdir = tmp_path / "reviews"
    rdir.mkdir()

    def mk_rev(name, b, t):
        p = rdir / f"{name}.md"
        p.write_text(f"# Review\n\nReviewed `{b}..{t}`.\nVERDICT: APPROVE\n")
        return review(f"{name}-rev", name, "approve", NOW - 10 * H, report=str(p))[0]

    tasks = [
        mk_rev("mml-m7-rmpair-r1", base, c_old_pair),
        mk_rev("mml-m7-rmsq-r1", base, c_old_sq2),
        mk_rev("mml-m7-rmbad-r1", base, c_old_bad),
        mk_rev("mml-m7-innerunack-r1", base, c_inner),
        mk_rev("mml-m7-outerack-r1", c_inner, c_outer),
        mk_rev("mml-m7-wrongsha-r1", base, c_wrong_sha),
    ]

    au, _ = fr.collect_approved_unmerged(str(repo), "mml1-2.0", tasks, [], orch_dir=orch)
    assert {x["task"] for x in au["outer"]} == {"mml-m7-rmbad-r1", "mml-m7-innerunack-r1", "mml-m7-wrongsha-r1"}
    assert [x["task"] for x in au["acknowledged"]] == ["mml-m7-outerack-r1"]
    assert au["unreadable"] == []

    f, alerts = run(data(tasks=tasks, approved_unmerged=au))
    assert f["approved_unmerged"]["acknowledged_n"] == 1
    assert any(k == "approved_unmerged_hours" for k, _, _ in alerts)
    md = fr.render_md(f, alerts, NOW)
    assert "acknowledged: 1 tip(s)" in md
    assert "mml-m7-outerack-r1" in md and "intentionally superseded by later rewrite" in md

    # Malformed lines in rebuild-map and unmerged-ack fail closed as GAPs
    (orch / "rebuild-map-bad.txt").write_text("not a valid rebuild line\n")
    (orch / "unmerged-ack.txt").write_text("mml-m7-x-r1 123456 missing-7-hex\nmml-m7-y-r1 abcdef1234\n")
    _, _, rm_gaps = fr.parse_rebuild_maps(orch)
    ack_entries, ack_gaps = fr.parse_unmerged_ack(orch)
    assert len(rm_gaps) == 1 and "rebuild-map-bad.txt:1" in rm_gaps[0]["reason"]
    assert ack_entries == [] and len(ack_gaps) == 2


@pytest.mark.parametrize("state,is_via", [
    ("queued", True), ("ready", True), ("running", True), ("parked", True),
    ("done", False), ("failed", False), ("cancelled", False), ("mystery", False), (None, False),
])
def test_approved_unmerged_rule3_via_live_branch_closed_states(state, is_via, tmp_path, monkeypatch):
    """Rule 3 + Contract (f): a tip contained in a live coder task's branch is shown as `via BRANCH` without alert
    until that task ends; closed state list refuses ended and unknown states."""
    monkeypatch.setattr(fr.subprocess, "run", _REAL_SUBPROCESS_RUN)
    repo, g, base, make_commit = _real_git_repo(tmp_path)

    c_tip = make_commit(base, "br-feature", "feat.txt", "feat\n", "[tools] m7-feat20a r1: approved feature")
    c_stack = make_commit(c_tip, "gfx-stack", "stack.txt", "stack\n", "[tools] m7-gfxstack20a r1: stack")
    # Deeper branch also containing c_tip: closest branch (gfx-stack) must win
    make_commit(c_stack, "frame-rate", "fps.txt", "fps\n", "[tools] m7-pace20a r1: child")
    g("checkout", "-q", "mml1-2.0")

    rdir = tmp_path / "reviews"
    rdir.mkdir()
    rp = rdir / "m7-feat20a-r1-review.md"
    rp.write_text(f"# Review\n\nReviewed `{base}..{c_tip}`.\nVERDICT: APPROVE\n")
    brief_stack = rdir / "m7-gfxstack20a-r1-task.md"
    brief_stack.write_text("**Step 0:** none: work in /tmp/x on the new local branch gfx-stack from abc1234;\n")
    brief_child = rdir / "m7-pace20a-r1-task.md"
    brief_child.write_text("**Step 0:** none: work in /tmp/y on the new local branch frame-rate from def5678;\n")

    tasks = [
        review("mml-m7-feat20a-r1-review", "mml-m7-feat20a-r1", "approve", NOW - 10 * H, report=str(rp))[0],
        dict(task("mml-m7-gfxstack20a-r1", lane="lane1", role="code", state=state), brief=str(brief_stack)),
        dict(task("mml-m7-pace20a-r1", lane="decomp", role="code", state=state), brief=str(brief_child)),
    ]

    au, _ = fr.collect_approved_unmerged(str(repo), "mml1-2.0", tasks, [])
    f, alerts = run(data(tasks=tasks, approved_unmerged=au))
    md = fr.render_md(f, alerts, NOW)
    if is_via:
        assert au["outer"] == []
        assert len(au["via"]) == 1 and au["via"][0]["via"] == "gfx-stack"
        assert not any(k == "approved_unmerged_hours" for k, _, _ in alerts)
        assert "via gfx-stack" in md
    else:
        assert au["via"] == []
        assert len(au["outer"]) == 1 and au["outer"][0]["task"] == "mml-m7-feat20a-r1"
        assert any(k == "approved_unmerged_hours" for k, _, _ in alerts)


@pytest.mark.parametrize("failing_cmd", [
    "for-each-ref", "name-only", "cherry-picked", "subjects", "patch-log", "patch-id",
])
def test_approved_unmerged_new_git_children_fail_closed(failing_cmd, tmp_path, monkeypatch):
    """Contract (c): every new git child process checks exit status and raises CollectError on non-zero."""
    rdir = tmp_path / "r"
    rdir.mkdir()
    rp = rdir / "r.md"
    rp.write_text("Reviewed `aaaaaaa..bbbbbbb`.\n")
    tasks = [review("r1", "mml-m7-x-r1", "approve", NOW - H, report=str(rp))[0]]
    a40, b40 = "a" * 40, "b" * 40

    def fake(cmd, cwd=None, timeout=None, input=None):
        if "for-each-ref" in cmd:
            return (1, "", "err") if failing_cmd == "for-each-ref" else (0, f"refs/heads/mml1-2.0 {a40}\n", "")
        if "cat-file" in cmd:
            return 0, f"{a40} commit\n{b40} commit\n", ""
        if "rev-list" in cmd:
            return 0, f"{b40} {a40}\n", ""
        if "--name-only" in cmd:
            return (1, "", "err") if failing_cmd == "name-only" else (0, f"\x1e{b40}\x00[tools] subj\nfoo.py\n", "")
        if "--grep=(cherry picked from commit " in cmd:
            return (1, "", "err") if failing_cmd == "cherry-picked" else (0, "", "")
        if "--no-merges" in cmd:
            return (1, "", "err") if failing_cmd == "subjects" else (0, f"{a40}\x00[tools] subj\n", "")
        if "-p" in cmd:
            return (1, "", "err") if failing_cmd == "patch-log" else (0, f"commit {b40}\ndiff --git a/x b/x\n", "")
        if "patch-id" in cmd:
            return (1, "", "err") if failing_cmd == "patch-id" else (0, "", "")
        return 0, "", ""

    monkeypatch.setattr(fr, "_run", fake)
    with pytest.raises(fr.CollectError):
        fr.collect_approved_unmerged(str(tmp_path), "mml1-2.0", tasks, [])


def test_incomplete_run_lists_held_in_force_alert_as_not_rechecked(env, monkeypatch, capsys):
    """Carried P3 #1 from m7-flowlimit20a r1: when an alert is in force and a later run cannot read its query,
    the report keeps it in the title count and under Alerts in force as `not re-checked (QUERY unread)`,
    without re-notifying it, and restores it cleanly once the query succeeds again."""
    au_active = {"outer": [{"review": "r1", "task": "tX", "rev": "123456789", "full_rev": "1" * 40,
                            "finished": NOW - 10 * H, "since": NOW - 10 * H, "commits": 2, "contained": []}],
                 "via": [], "acknowledged": [], "unreadable": [], "commits": 2, "unmerged_commits_total": 2}
    runs = [
        data(approved_unmerged=au_active),
        data(unread={"tips": "servbot tip ls timed out after 180s"}),
        data(approved_unmerged=au_active),
    ]
    idx = [0]
    monkeypatch.setattr(fr, "collect", lambda *a, **kw: runs[idx[0]])

    # Run 1: approved_unmerged_hours tX fires as new and is stored in flow.db.
    assert fr.main(env["argv"]) == 1
    out1 = capsys.readouterr().out
    assert "ALERT approved_unmerged_hours tX:" in out1

    # Run 2: tips unread -> servbot_unread fires, held approved_unmerged_hours tX shown in title & Alerts in force.
    idx[0] = 1
    assert fr.main(env["argv"] + ["--now", str(NOW + 900)]) == 1
    out2 = capsys.readouterr().out
    assert "ALERT servbot_unread tips:" in out2
    assert "approved_unmerged_hours" not in out2  # not re-notified
    md2 = (env["orch"] / "flow-report.md").read_text()
    assert "2 alert(s) in force:" in md2
    assert "servbot_unread tips" in md2 and "approved_unmerged_hours tX" in md2
    assert "ALERT approved_unmerged_hours tX: not re-checked (tips unread)" in md2

    # Run 3: tips readable again -> approved_unmerged_hours tX is back in force, NOT reported as new.
    idx[0] = 2
    assert fr.main(env["argv"] + ["--now", str(NOW + 1800)]) == 0
    assert capsys.readouterr().out == ""
    md3 = (env["orch"] / "flow-report.md").read_text()
    assert "1 alert(s) in force: approved_unmerged_hours tX" in md3
    assert "not re-checked" not in md3


# ---- m7-droptip20a: tip_ready_minutes suppressed while actively merging (up to 180m) -------------------------------------------

def test_tip_ready_merging_suppresses_alert_up_to_180m_and_renders_hhmm():
    rev = "288f2a5287ffb01d790bfd31e8ce69028f986b3c"
    def ready_data(ready_age_min, active_merge=None):
        t = open_tip(1, status="ready")
        t["tips"][0]["rev"] = rev
        t["tips"][0]["job"] = "j1"
        t["tips"][0]["reviews"] = [{"review": "r1"}]
        return data(tasks=[task("r1", role="review", finished=NOW - (ready_age_min + 5) * M)],
                    jobs=[{"id": "j1", "finished": NOW - ready_age_min * M}],
                    active_merge=active_merge, **t)
    # Without active_merge: 60m ready -> alerts (>30m).
    assert "tip_ready_minutes" in keys(run(ready_data(60, None))[1])
    # Actively merging for 60m (<=180m): no alert, rendered as "merging since HH:MM".
    since_merge = NOW - 60 * M
    f, alerts = run(ready_data(75, {"since": since_merge, "revs": [rev]}))
    assert "tip_ready_minutes" not in keys(alerts)
    hhmm = fr.time.strftime("%H:%M", fr.time.localtime(since_merge))
    assert f"merging since {hhmm}" in fr.render_md(f, alerts, NOW)
    # Exact 180m boundary: no alert (strict >).
    assert "tip_ready_minutes" not in keys(run(ready_data(190, {"since": NOW - 180 * M, "revs": [rev]}))[1])
    # 181m (old record): alerts with limit 180m.
    _, alerts_old = run(ready_data(190, {"since": NOW - 181 * M, "revs": [rev]}))
    assert any(k == "tip_ready_minutes" and "180m" in msg for k, _, msg in alerts_old)
    # Different rev merging: this tip still alerts as now.
    assert "tip_ready_minutes" in keys(run(ready_data(60, {"since": NOW - 10 * M, "revs": ["a" * 40]}))[1])
    # Future/bogus merging_since: ignored, alerts as now.
    assert "tip_ready_minutes" in keys(run(ready_data(60, {"since": NOW + 60, "revs": [rev]}))[1])


def test_active_merge_reads_real_mergetip_lock_and_log(tmp_path):
    """Real lock + real mergetip.log lines from 2026-12-25 15:28-15:51: lock held vs dead service, batch, dropped, finished."""
    import fcntl
    orch = tmp_path / "orch"
    orch.mkdir()
    r1 = "288f2a5287ffb01d790bfd31e8ce69028f986b3c"
    r2 = "3d3c546d282ada4041d12028283a60048083bf0d"
    # No files -> None.
    assert fr.active_merge(orch) is None
    (orch / "mergetip.lock").write_text("")
    (orch / "mergetip.log").write_text(f"=== 2026-12-25 15:28:41 lane6 {r1}\n2026-12-25 15:29:42 watching 261225-152941-13a4a5\n")
    # Lock not held (dead service) -> None.
    assert fr.active_merge(orch) is None
    # Hold lock in a child process so flock is genuinely held across open file descriptions.
    holder = subprocess.Popen(
        [sys.executable, "-c",
         "import fcntl, sys, time; f = open(sys.argv[1], 'ab'); fcntl.flock(f, fcntl.LOCK_EX | fcntl.LOCK_NB); print('locked', flush=True); time.sleep(60)",
         str(orch / "mergetip.lock")],
        stdout=subprocess.PIPE, text=True,
    )
    try:
        assert holder.stdout.readline().strip() == "locked"
        # Single active merge, even if later log output contains a stray "=== " line.
        (orch / "mergetip.log").write_text(
            f"=== 2026-12-25 15:28:41 lane6 {r1}\n=== stray log marker ===\n2026-12-25 15:29:42 watching 261225-152941-13a4a5\n"
        )
        got = fr.active_merge(orch)
        assert got is not None and got["revs"] == [r1]
        assert fr.time.strftime("%H:%M", fr.time.localtime(got["since"])) == "15:28"
        # Real batch line with 2 tips.
        (orch / "mergetip.log").write_text(
            f"=== 2026-12-25 14:36:09 batch of 2: lane6 {r1}; lane4 {r2}; \n"
            f"BATCH build on 1c51765d42f0ca1fe516ba5b8f66bbbf502b6245 (earlier BATCH records are void)\n"
        )
        got = fr.active_merge(orch)
        assert got is not None and got["revs"] == sorted([r1, r2])
        # Batch with one tip dropped -> only the remaining tip is merging.
        (orch / "mergetip.log").write_text(
            f"=== 2026-12-25 14:36:09 batch of 2: lane6 {r1}; lane4 {r2}; \n"
            f"BATCH build on 1c51765d42f0ca1fe516ba5b8f66bbbf502b6245 (earlier BATCH records are void)\n"
            f"BATCH dropped lane4 {r2}: MERGE CONFLICT\n"
        )
        assert fr.active_merge(orch)["revs"] == [r1]
        # Terminal CHECK FAILED line -> finished, not actively merging.
        (orch / "mergetip.log").write_text(
            f"=== 2026-12-25 15:28:41 lane6 {r1}\n"
            f"CHECK FAILED (MJS: cancelled; no worker verdict) in lane6 (nothing merged; MJS 261225-152941-13a4a5; see L)\n"
        )
        assert fr.active_merge(orch) is None
        # Unparseable header -> None (fail closed).
        (orch / "mergetip.log").write_text("=== 2026-12-25 15:28:41 batch of 2: bad\n")
        assert fr.active_merge(orch) is None
    finally:
        holder.terminate()
        holder.wait(timeout=5)
    # After holder exits (dead service): lock released -> None.
    (orch / "mergetip.log").write_text(f"=== 2026-12-25 15:28:41 lane6 {r1}\n")
    assert fr.active_merge(orch) is None


# ---- m7-flowpicked20afix1: merge commits with resolution changes of their own ---------------------------------------------------

def test_approved_unmerged_merge_with_own_changes_reported_and_controls(tmp_path, monkeypatch):
    """Real-git regression for m7-flowpicked20afix1:
    1) Reviewer's case: merge with an adjustment file in neither parent, both parents cherry-picked -x -> REPORTED.
    2) Same resolution landed by merge -> NOT reported.
    3) Same resolution landed by `git cherry-pick -m 1 -x` -> NOT reported.
    4) Same resolution landed by `git cherry-pick -m 1` (without -x, after both parents landed and onto parent 1) -> NOT reported.
    5) Plain merge (empty --remerge-diff), both parents cherry-picked -x -> NOT reported.
    6) Conflict resolved to one side's text: non-empty --remerge-diff -> REPORTED until the merge lands."""
    monkeypatch.setattr(fr.subprocess, "run", _REAL_SUBPROCESS_RUN)

    def _new_repo(sub):
        r, g, base, make_commit = _real_git_repo(tmp_path / sub)
        rdir = tmp_path / sub / "reviews"
        rdir.mkdir()

        def mk_rev(name, b, t):
            p = rdir / f"{name}.md"
            p.write_text(f"# Review\n\nReviewed `{b}..{t}`.\nVERDICT: APPROVE\n")
            return review(f"{name}-rev", name, "approve", NOW - 10 * H, report=str(p))[0]

        return r, g, base, make_commit, mk_rev

    # 1) Reviewer's case: merge adds adj.txt (in neither parent); parents cherry-picked -x into mml1-2.0 -> REPORTED.
    r1, g1, base1, mc1, mk1 = _new_repo("reviewer_case")
    c1 = mc1(base1, "b1", "f1.txt", "one\n", "[tools] m7-m1-r1: f1")
    c2 = mc1(base1, "b2", "f2.txt", "two\n", "[tools] m7-m2-r1: f2")
    g1("checkout", "-q", "b1")
    g1("merge", "--no-commit", "--no-ff", "b2")
    (r1 / "adj.txt").write_text("integration adjustment\n")
    g1("add", "adj.txt")
    g1("commit", "-q", "-m", "[tools] m7-m1-r1: merge b2 with adjustment")
    m_adj = g1("rev-parse", "HEAD")
    g1("checkout", "-q", "mml1-2.0")
    g1("cherry-pick", "-x", c1)
    g1("cherry-pick", "-x", c2)
    assert not (r1 / "adj.txt").exists()  # independent oracle: adjustment absent from integration
    au1, _ = fr.collect_approved_unmerged(str(r1), "mml1-2.0", [mk1("mml-m7-madj-r1", base1, m_adj)], [])
    assert [x["task"] for x in au1["outer"]] == ["mml-m7-madj-r1"]
    assert au1["outer"][0]["commits"] == 1
    assert au1["commits"] == 1
    assert au1["unreadable"] == []

    # 2) Control: same resolution really landed by merge into mml1-2.0 -> NOT reported.
    g1("merge", "--no-ff", "-m", "merge m_adj", m_adj)
    assert (r1 / "adj.txt").read_text() == "integration adjustment\n"
    au2, _ = fr.collect_approved_unmerged(str(r1), "mml1-2.0", [mk1("mml-m7-madj-r1", base1, m_adj)], [])
    assert au2["outer"] == [] and au2["commits"] == 0 and au2["unreadable"] == []

    # 3) Control: same resolution landed by `git cherry-pick -m 1 -x` -> NOT reported.
    r3, g3, base3, mc3, mk3 = _new_repo("cp_m1_x")
    c3a = mc3(base3, "b1", "f1.txt", "one\n", "[tools] m7-cp3a-r1: f1")
    c3b = mc3(base3, "b2", "f2.txt", "two\n", "[tools] m7-cp3b-r1: f2")
    g3("checkout", "-q", "b1")
    g3("merge", "--no-commit", "--no-ff", "b2")
    (r3 / "adj.txt").write_text("integration adjustment\n")
    g3("add", "adj.txt")
    g3("commit", "-q", "-m", "[tools] m7-cp3-r1: merge b2 with adjustment")
    m3 = g3("rev-parse", "HEAD")
    g3("checkout", "-q", "mml1-2.0")
    g3("cherry-pick", "-x", c3a)
    g3("cherry-pick", "-x", c3b)
    g3("cherry-pick", "-m", "1", "-x", m3)
    assert (r3 / "adj.txt").read_text() == "integration adjustment\n"
    au3, _ = fr.collect_approved_unmerged(str(r3), "mml1-2.0", [mk3("mml-m7-cp3-r1", base3, m3)], [])
    assert au3["outer"] == [] and au3["commits"] == 0 and au3["unreadable"] == []

    # 4a) Control: `git cherry-pick -m 1` WITHOUT -x (after both parents already landed) -> NOT reported (remerge patch-id).
    r4a, g4a, base4a, mc4a, mk4a = _new_repo("cp_m1_nox_both")
    c4a1 = mc4a(base4a, "b1", "f1.txt", "one\n", "[tools] m7-cp4a1-r1: f1")
    c4a2 = mc4a(base4a, "b2", "f2.txt", "two\n", "[tools] m7-cp4a2-r1: f2")
    g4a("checkout", "-q", "b1")
    g4a("merge", "--no-commit", "--no-ff", "b2")
    (r4a / "adj.txt").write_text("integration adjustment\n")
    g4a("add", "adj.txt")
    g4a("commit", "-q", "-m", "[tools] m7-cp4a-r1: merge b2 with adjustment")
    m4a = g4a("rev-parse", "HEAD")
    g4a("checkout", "-q", "mml1-2.0")
    g4a("cherry-pick", "-x", c4a1)
    g4a("cherry-pick", "-x", c4a2)
    g4a("cherry-pick", "-m", "1", m4a)
    assert (r4a / "adj.txt").read_text() == "integration adjustment\n"
    au4a, _ = fr.collect_approved_unmerged(str(r4a), "mml1-2.0", [mk4a("mml-m7-cp4a-r1", base4a, m4a)], [])
    assert au4a["outer"] == [] and au4a["commits"] == 0 and au4a["unreadable"] == []

    # 4b) Control: `git cherry-pick -m 1` WITHOUT -x onto parent 1 (first-parent patch-id) -> NOT reported.
    r4b, g4b, base4b, mc4b, mk4b = _new_repo("cp_m1_nox_p1")
    c4b1 = mc4b(base4b, "b1", "f1.txt", "one\n", "[tools] m7-cp4b1-r1: f1")
    c4b2 = mc4b(base4b, "b2", "f2.txt", "two\n", "[tools] m7-cp4b2-r1: f2")
    g4b("checkout", "-q", "b1")
    g4b("merge", "--no-commit", "--no-ff", "b2")
    (r4b / "adj.txt").write_text("integration adjustment\n")
    g4b("add", "adj.txt")
    g4b("commit", "-q", "-m", "[tools] m7-cp4b-r1: merge b2 with adjustment")
    m4b = g4b("rev-parse", "HEAD")
    g4b("checkout", "-q", "mml1-2.0")
    g4b("cherry-pick", "-x", c4b1)
    g4b("cherry-pick", "-m", "1", m4b)
    assert (r4b / "adj.txt").read_text() == "integration adjustment\n"
    # c4b2 is still not individually in mml1-2.0 (only its merge m4b was picked), so test range c4b2..m4b (own = {c4b1, m4b}):
    au4b, _ = fr.collect_approved_unmerged(str(r4b), "mml1-2.0", [mk4b("mml-m7-cp4b-r1", c4b2, m4b)], [])
    assert au4b["outer"] == [] and au4b["commits"] == 0 and au4b["unreadable"] == []

    # 5) Control: plain merge (empty --remerge-diff), both parents cherry-picked -x -> NOT reported.
    r5, g5, base5, mc5, mk5 = _new_repo("plain_merge")
    c5a = mc5(base5, "b1", "p1.txt", "p1\n", "[tools] m7-p5a-r1: p1")
    c5b = mc5(base5, "b2", "p2.txt", "p2\n", "[tools] m7-p5b-r1: p2")
    g5("checkout", "-q", "b1")
    g5("merge", "--no-ff", "-m", "[tools] m7-p5-r1: plain merge b2", "b2")
    m5 = g5("rev-parse", "HEAD")
    g5("checkout", "-q", "mml1-2.0")
    g5("cherry-pick", "-x", c5a)
    g5("cherry-pick", "-x", c5b)
    au5, _ = fr.collect_approved_unmerged(str(r5), "mml1-2.0", [mk5("mml-m7-p5-r1", base5, m5)], [])
    assert au5["outer"] == [] and au5["commits"] == 0 and au5["unreadable"] == []

    # 6) Conflict resolved to one side's text: --remerge-diff is non-empty (discarding the other side is a merge decision),
    # so the merge stays REPORTED when parents land separately, and clears once the merge itself lands.
    r6, g6, base6, mc6, mk6 = _new_repo("conflict_one_side")
    c6a = mc6(base6, "b1", "shared.txt", "side1\n", "[tools] m7-c6a-r1: side1")
    c6b = mc6(base6, "b2", "shared.txt", "side2\n", "[tools] m7-c6b-r1: side2")
    g6("checkout", "-q", "b1")
    res = _REAL_SUBPROCESS_RUN(["git", "merge", "--no-ff", "b2"], cwd=str(r6), capture_output=True, text=True)
    assert res.returncode != 0  # real conflict
    (r6 / "shared.txt").write_text("side1\n")  # resolved to side1's exact text
    g6("add", "shared.txt")
    g6("commit", "-q", "-m", "[tools] m7-c6-r1: merge b2 keeping side1")
    m6 = g6("rev-parse", "HEAD")
    g6("checkout", "-q", "mml1-2.0")
    g6("cherry-pick", "-x", c6a)
    # Picking c6b on top with -X theirs simulates parents landing with side2 winning instead of m6's side1 resolution:
    g6("cherry-pick", "-x", "-X", "theirs", c6b)
    assert (r6 / "shared.txt").read_text() == "side2\n"
    au6, _ = fr.collect_approved_unmerged(str(r6), "mml1-2.0", [mk6("mml-m7-c6-r1", base6, m6)], [])
    assert [x["task"] for x in au6["outer"]] == ["mml-m7-c6-r1"]
    assert au6["outer"][0]["commits"] == 1
    assert au6["unreadable"] == []
    # Once m6 itself is merged into mml1-2.0, it clears:
    g6("merge", "--no-ff", "-X", "theirs", "-m", "land m6", m6)
    au6_done, _ = fr.collect_approved_unmerged(str(r6), "mml1-2.0", [mk6("mml-m7-c6-r1", base6, m6)], [])
    assert au6_done["outer"] == [] and au6_done["commits"] == 0


def test_approved_unmerged_merge_octopus_and_remerge_refusal_gap(tmp_path, monkeypatch):
    """Fail-closed / Contract (b)/(c): an octopus merge (>2 parents) or a git refusal/warning on
    `git show --remerge-diff` emits a GAP line in `unreadable` and NEVER counts the merge as merged."""
    monkeypatch.setattr(fr.subprocess, "run", _REAL_SUBPROCESS_RUN)
    repo, g, base, make_commit = _real_git_repo(tmp_path / "octo")
    c1 = make_commit(base, "b1", "a.txt", "a\n", "[tools] m7-o1-r1: a")
    c2 = make_commit(base, "b2", "b.txt", "b\n", "[tools] m7-o2-r1: b")
    c3 = make_commit(base, "b3", "c.txt", "c\n", "[tools] m7-o3-r1: c")
    g("checkout", "-q", "b1")
    g("merge", "--no-ff", "-m", "[tools] m7-octo-r1: octopus merge", "b2", "b3")
    m_octo = g("rev-parse", "HEAD")
    g("checkout", "-q", "mml1-2.0")
    for c in (c1, c2, c3):
        g("cherry-pick", "-x", c)
    rdir = tmp_path / "octo" / "reviews"
    rdir.mkdir()
    rp = rdir / "octo.md"
    rp.write_text(f"# Review\n\nReviewed `{base}..{m_octo}`.\nVERDICT: APPROVE\n")
    tasks = [review("mml-m7-octo-r1-rev", "mml-m7-octo-r1", "approve", NOW - 10 * H, report=str(rp))[0]]

    au_octo, _ = fr.collect_approved_unmerged(str(repo), "mml1-2.0", tasks, [])
    assert len(au_octo["unreadable"]) == 1
    assert "octopus merge" in au_octo["unreadable"][0]["reason"]
    assert [x["task"] for x in au_octo["outer"]] == ["mml-m7-octo-r1"]
    assert au_octo["commits"] == 1

    # Old git refusing --remerge-diff (exit 129) -> GAP, never merged.
    r2, g2, base2, mc2 = _real_git_repo(tmp_path / "oldgit")
    x1 = mc2(base2, "b1", "a.txt", "a\n", "[tools] m7-og1-r1: a")
    x2 = mc2(base2, "b2", "b.txt", "b\n", "[tools] m7-og2-r1: b")
    g2("checkout", "-q", "b1")
    g2("merge", "--no-ff", "-m", "[tools] m7-og-r1: merge", "b2")
    m_og = g2("rev-parse", "HEAD")
    g2("checkout", "-q", "mml1-2.0")
    g2("cherry-pick", "-x", x1)
    g2("cherry-pick", "-x", x2)
    rp2 = tmp_path / "oldgit" / "rev.md"
    rp2.write_text(f"# Review\n\nReviewed `{base2}..{m_og}`.\nVERDICT: APPROVE\n")
    tasks2 = [review("mml-m7-og-r1-rev", "mml-m7-og-r1", "approve", NOW - 10 * H, report=str(rp2))[0]]

    real_run = fr._run

    def refuse_remerge(cmd, cwd=None, timeout=None, input=None):
        if "--remerge-diff" in cmd:
            return 129, "", "fatal: unrecognized argument: --remerge-diff\n"
        return real_run(cmd, cwd=cwd, timeout=timeout, input=input)

    monkeypatch.setattr(fr, "_run", refuse_remerge)
    au_old, _ = fr.collect_approved_unmerged(str(r2), "mml1-2.0", tasks2, [])
    assert len(au_old["unreadable"]) == 1
    assert "--remerge-diff failed (exit 129)" in au_old["unreadable"][0]["reason"]
    assert [x["task"] for x in au_old["outer"]] == ["mml-m7-og-r1"]
    assert au_old["commits"] == 1

    # Exit 0 with stderr warning from --remerge-diff -> GAP, never merged.
    def warn_remerge(cmd, cwd=None, timeout=None, input=None):
        if "--remerge-diff" in cmd:
            return 0, "", "warning: cannot do remerge-diff\n"
        return real_run(cmd, cwd=cwd, timeout=timeout, input=input)

    monkeypatch.setattr(fr, "_run", warn_remerge)
    au_warn, _ = fr.collect_approved_unmerged(str(r2), "mml1-2.0", tasks2, [])
    assert len(au_warn["unreadable"]) == 1
    assert "--remerge-diff warned" in au_warn["unreadable"][0]["reason"]
    assert [x["task"] for x in au_warn["outer"]] == ["mml-m7-og-r1"]
    assert au_warn["commits"] == 1


# ---- m7-flowpicked20afix2: content-based resolution check for cherry-picked conflicted merges ----------------------------------

def test_approved_unmerged_conflict_resolution_content_fallback(tmp_path, monkeypatch):
    """Real-git regressions for m7-flowpicked20afix2:
    1) Reviewer's case: conflicted merge picked with `git cherry-pick -m 1 -X theirs MERGE` without -x
       after both parents landed -> REPORTED before pick, GONE after pick.
    2) Multi-line file where integration has an unrelated edit elsewhere (blobs differ) -> GONE via hunk+neighbours check.
    3) Resolution landed then later modified on the same line -> GONE via blob-since-merge-base check.
    4) Same as (1) with resolution NOT landed (before pick and with same-subject no-op pick) -> REPORTED.
    5) Two-file conflict resolution of which only ONE file landed -> REPORTED until both land.
    6) Resolution whose lines (and even neighbours) also stand elsewhere in the file by chance -> REPORTED."""
    monkeypatch.setattr(fr.subprocess, "run", _REAL_SUBPROCESS_RUN)

    def _new_repo(sub):
        r, g, base, make_commit = _real_git_repo(tmp_path / sub)
        rdir = tmp_path / sub / "reviews"
        rdir.mkdir()

        def mk_rev(name, b, t):
            p = rdir / f"{name}.md"
            p.write_text(f"# Review\n\nReviewed `{b}..{t}`.\nVERDICT: APPROVE\n")
            return review(f"{name}-rev", name, "approve", NOW - 10 * H, report=str(p))[0]

        return r, g, base, make_commit, mk_rev

    # 1) Reviewer's exact case: 1-file conflict, both parents picked (-X theirs on 2nd), then `cherry-pick -m 1 -X theirs` no -x.
    r1, g1, base1, mc1, mk1 = _new_repo("rev_case")
    (r1 / "shared.txt").write_text("base\n")
    g1("add", "shared.txt")
    g1("commit", "-q", "-m", "[tools] seed shared.txt")
    seed1 = g1("rev-parse", "HEAD")
    c1a = mc1(seed1, "b1", "shared.txt", "side1\n", "[tools] m7-cf1a-r1: side1")
    c1b = mc1(seed1, "b2", "shared.txt", "side2\n", "[tools] m7-cf1b-r1: side2")
    g1("checkout", "-q", "b1")
    res1 = _REAL_SUBPROCESS_RUN(["git", "merge", "--no-ff", "b2"], cwd=str(r1), capture_output=True, text=True)
    assert res1.returncode != 0
    (r1 / "shared.txt").write_text("approved resolution\n")
    g1("add", "shared.txt")
    g1("commit", "-q", "-m", "[tools] m7-cf1-r1: resolve shared conflict")
    m1 = g1("rev-parse", "HEAD")
    g1("checkout", "-q", "mml1-2.0")
    g1("cherry-pick", "-x", c1a)
    g1("cherry-pick", "-x", "-X", "theirs", c1b)
    assert (r1 / "shared.txt").read_text() == "side2\n"
    au1_before, _ = fr.collect_approved_unmerged(str(r1), "mml1-2.0", [mk1("mml-m7-cf1-r1", seed1, m1)], [])
    assert [x["task"] for x in au1_before["outer"]] == ["mml-m7-cf1-r1"]
    assert au1_before["outer"][0]["commits"] == 1
    assert au1_before["unreadable"] == []
    # Now pick the merge resolution without -x:
    g1("cherry-pick", "-m", "1", "-X", "theirs", m1)
    assert (r1 / "shared.txt").read_text() == "approved resolution\n"  # independent oracle
    au1_after, _ = fr.collect_approved_unmerged(str(r1), "mml1-2.0", [mk1("mml-m7-cf1-r1", seed1, m1)], [])
    assert au1_after["outer"] == [] and au1_after["via"] == [] and au1_after["commits"] == 0 and au1_after["unreadable"] == []

    # 2) Multi-line file where integration has an unrelated edit at top (blobs never match -> hunk+neighbours proves it).
    r2, g2, _, mc2, mk2 = _new_repo("multiline_hunk")
    base_lines = [f"line {i}" for i in range(1, 16)]
    base_lines[10] = "base_mid"
    (r2 / "multi.txt").write_text("\n".join(base_lines) + "\n")
    g2("add", "multi.txt")
    g2("commit", "-q", "-m", "[tools] seed multi.txt")
    seed2 = g2("rev-parse", "HEAD")
    s1_lines = list(base_lines)
    s1_lines[10] = "side1_mid"
    s2_lines = list(base_lines)
    s2_lines[10] = "side2_mid"
    c2a = mc2(seed2, "b1", "multi.txt", "\n".join(s1_lines) + "\n", "[tools] m7-cf2a-r1: side1")
    c2b = mc2(seed2, "b2", "multi.txt", "\n".join(s2_lines) + "\n", "[tools] m7-cf2b-r1: side2")
    g2("checkout", "-q", "b1")
    res2 = _REAL_SUBPROCESS_RUN(["git", "merge", "--no-ff", "b2"], cwd=str(r2), capture_output=True, text=True)
    assert res2.returncode != 0
    res_lines = list(base_lines)
    res_lines[10] = "approved_mid"
    (r2 / "multi.txt").write_text("\n".join(res_lines) + "\n")
    g2("add", "multi.txt")
    g2("commit", "-q", "-m", "[tools] m7-cf2-r1: resolve multi conflict")
    m2 = g2("rev-parse", "HEAD")
    g2("checkout", "-q", "mml1-2.0")
    # Unrelated edit at line 1 in integration so blobs will never match m2's blob:
    int_lines = list(base_lines)
    int_lines[0] = "integration_header"
    (r2 / "multi.txt").write_text("\n".join(int_lines) + "\n")
    g2("add", "multi.txt")
    g2("commit", "-q", "-m", "[tools] unrelated header edit")
    g2("cherry-pick", "-x", c2a)
    g2("cherry-pick", "-x", "-X", "theirs", c2b)
    g2("cherry-pick", "-m", "1", "-X", "theirs", m2)
    cur2 = (r2 / "multi.txt").read_text().splitlines()
    assert cur2[0] == "integration_header" and cur2[10] == "approved_mid"  # independent oracle
    au2, _ = fr.collect_approved_unmerged(str(r2), "mml1-2.0", [mk2("mml-m7-cf2-r1", seed2, m2)], [])
    assert au2["outer"] == [] and au2["commits"] == 0 and au2["unreadable"] == []

    # A line above moves the same conflict. A second copy with the original
    # site overwritten must still be refused (case 7 below).
    for shifted in (["inserted"] + cur2, cur2[1:]):
        (r2 / "multi.txt").write_text("\n".join(shifted) + "\n")
        g2("commit", "-qam", "[tools] shift the conflict")
        shifted_result, _ = fr.collect_approved_unmerged(
            str(r2), "mml1-2.0", [mk2("mml-m7-cf2-r1", seed2, m2)], [])
        assert shifted_result["commits"] == 0 and not shifted_result["unreadable"]

    # 3) Resolution landed via cherry-pick -m 1 -X theirs without -x, then a later commit overwrote the same line ->
    #    blob-since-merge-base proves it landed.
    (r1 / "shared.txt").write_text("later follow-up edit\n")
    g1("add", "shared.txt")
    g1("commit", "-q", "-m", "[tools] later edit to shared.txt")
    assert (r1 / "shared.txt").read_text() == "later follow-up edit\n"
    au3, _ = fr.collect_approved_unmerged(str(r1), "mml1-2.0", [mk1("mml-m7-cf1-r1", seed1, m1)], [])
    assert au3["outer"] == [] and au3["commits"] == 0 and au3["unreadable"] == []

    # 4) Same as (1) with resolution NOT landed (even with a same-subject commit that left side2 in place) -> REPORTED.
    r4, g4, _, mc4, mk4 = _new_repo("not_landed")
    (r4 / "shared.txt").write_text("base\n")
    g4("add", "shared.txt")
    g4("commit", "-q", "-m", "[tools] seed shared.txt")
    seed4 = g4("rev-parse", "HEAD")
    c4a = mc4(seed4, "b1", "shared.txt", "side1\n", "[tools] m7-cf4a-r1: side1")
    c4b = mc4(seed4, "b2", "shared.txt", "side2\n", "[tools] m7-cf4b-r1: side2")
    g4("checkout", "-q", "b1")
    res4 = _REAL_SUBPROCESS_RUN(["git", "merge", "--no-ff", "b2"], cwd=str(r4), capture_output=True, text=True)
    assert res4.returncode != 0
    (r4 / "shared.txt").write_text("approved resolution\n")
    g4("add", "shared.txt")
    g4("commit", "-q", "-m", "[tools] m7-cf4-r1: resolve shared conflict")
    m4 = g4("rev-parse", "HEAD")
    g4("checkout", "-q", "mml1-2.0")
    g4("cherry-pick", "-x", c4a)
    g4("cherry-pick", "-x", "-X", "theirs", c4b)
    # Commit with the SAME subject but leaving side2 (so content fallback is exercised and must refuse):
    g4("commit", "-q", "--allow-empty", "-m", "[tools] m7-cf4-r1: resolve shared conflict")
    assert (r4 / "shared.txt").read_text() == "side2\n"
    au4, _ = fr.collect_approved_unmerged(str(r4), "mml1-2.0", [mk4("mml-m7-cf4-r1", seed4, m4)], [])
    assert [x["task"] for x in au4["outer"]] == ["mml-m7-cf4-r1"]
    assert au4["outer"][0]["commits"] == 1

    # 5) Two-file conflict resolution where ONLY ONE of two files landed -> REPORTED.
    r5, g5, _, _, mk5 = _new_repo("one_of_two")
    (r5 / "a.txt").write_text("base a\n")
    (r5 / "b.txt").write_text("base b\n")
    g5("add", "a.txt", "b.txt")
    g5("commit", "-q", "-m", "[tools] seed a and b")
    seed5 = g5("rev-parse", "HEAD")
    g5("checkout", "-q", "-b", "b1", seed5)
    (r5 / "a.txt").write_text("side1 a\n")
    (r5 / "b.txt").write_text("side1 b\n")
    g5("add", "a.txt", "b.txt")
    g5("commit", "-q", "-m", "[tools] m7-cf5a-r1: side1 ab")
    c5a = g5("rev-parse", "HEAD")
    g5("checkout", "-q", "-b", "b2", seed5)
    (r5 / "a.txt").write_text("side2 a\n")
    (r5 / "b.txt").write_text("side2 b\n")
    g5("add", "a.txt", "b.txt")
    g5("commit", "-q", "-m", "[tools] m7-cf5b-r1: side2 ab")
    c5b = g5("rev-parse", "HEAD")
    g5("checkout", "-q", "b1")
    res5 = _REAL_SUBPROCESS_RUN(["git", "merge", "--no-ff", "b2"], cwd=str(r5), capture_output=True, text=True)
    assert res5.returncode != 0
    (r5 / "a.txt").write_text("approved a\n")
    (r5 / "b.txt").write_text("approved b\n")
    g5("add", "a.txt", "b.txt")
    g5("commit", "-q", "-m", "[tools] m7-cf5-r1: resolve both files")
    m5 = g5("rev-parse", "HEAD")
    g5("checkout", "-q", "mml1-2.0")
    g5("cherry-pick", "-x", c5a)
    g5("cherry-pick", "-x", "-X", "theirs", c5b)
    # Land ONLY a.txt's resolution in a same-subject commit, leaving b.txt at side2:
    (r5 / "a.txt").write_text("approved a\n")
    g5("add", "a.txt")
    g5("commit", "-q", "-m", "[tools] m7-cf5-r1: resolve both files")
    assert (r5 / "a.txt").read_text() == "approved a\n" and (r5 / "b.txt").read_text() == "side2 b\n"
    au5, _ = fr.collect_approved_unmerged(str(r5), "mml1-2.0", [mk5("mml-m7-cf5-r1", seed5, m5)], [])
    assert [x["task"] for x in au5["outer"]] == ["mml-m7-cf5-r1"]
    assert au5["outer"][0]["commits"] == 1

    # 6) Resolution whose lines also stand elsewhere in the file by chance -> REPORTED.
    #    6a: different neighbours at the chance site; 6b: identical neighbours at the chance site (occurrence count 1 < 2).
    for sub, same_neighbours in (("elsewhere_diff_ctx", False), ("elsewhere_same_ctx", True)):
        r6, g6, _, mc6, mk6 = _new_repo(sub)
        if same_neighbours:
            lines = [
                "ctx_a", "approved resolution", "ctx_b",
                "sep1", "sep2", "sep3", "sep4",
                "ctx_a", "base_slot", "ctx_b",
            ]
        else:
            lines = [
                "top_a", "approved resolution", "top_b",
                "sep1", "sep2", "sep3", "sep4",
                "mid_a", "base_slot", "mid_b",
            ]
        (r6 / "chance.txt").write_text("\n".join(lines) + "\n")
        g6("add", "chance.txt")
        g6("commit", "-q", "-m", "[tools] seed chance.txt")
        seed6 = g6("rev-parse", "HEAD")
        s1 = list(lines)
        s1[8] = "side1_slot"
        s2 = list(lines)
        s2[8] = "side2_slot"
        c6a = mc6(seed6, "b1", "chance.txt", "\n".join(s1) + "\n", "[tools] m7-cf6a-r1: side1")
        c6b = mc6(seed6, "b2", "chance.txt", "\n".join(s2) + "\n", "[tools] m7-cf6b-r1: side2")
        g6("checkout", "-q", "b1")
        res6 = _REAL_SUBPROCESS_RUN(["git", "merge", "--no-ff", "b2"], cwd=str(r6), capture_output=True, text=True)
        assert res6.returncode != 0
        resolved = list(lines)
        resolved[8] = "approved resolution"
        (r6 / "chance.txt").write_text("\n".join(resolved) + "\n")
        g6("add", "chance.txt")
        g6("commit", "-q", "-m", "[tools] m7-cf6-r1: resolve chance conflict")
        m6 = g6("rev-parse", "HEAD")
        g6("checkout", "-q", "mml1-2.0")
        g6("cherry-pick", "-x", c6a)
        g6("cherry-pick", "-x", "-X", "theirs", c6b)
        if same_neighbours:
            # Even if slot 8 was changed to something other than side2 (so removed lines aren't there),
            # merge had 2 copies of ctx_a/approved resolution/ctx_b while integration only has 1 -> REPORTED.
            other = list(lines)
            other[8] = "unrelated_slot"
            (r6 / "chance.txt").write_text("\n".join(other) + "\n")
            g6("add", "chance.txt")
            g6("commit", "-q", "-m", "[tools] m7-cf6-r1: resolve chance conflict")
        else:
            g6("commit", "-q", "--allow-empty", "-m", "[tools] m7-cf6-r1: resolve chance conflict")
        text6 = (r6 / "chance.txt").read_text()
        assert "approved resolution" in text6  # stands elsewhere in the file by chance
        assert text6.splitlines()[8] != "approved resolution"  # independent oracle: not resolved at conflict site
        au6, _ = fr.collect_approved_unmerged(str(r6), "mml1-2.0", [mk6(f"mml-m7-cf6-{sub}-r1", seed6, m6)], [])
        assert [x["task"] for x in au6["outer"]] == [f"mml-m7-cf6-{sub}-r1"]
        assert au6["outer"][0]["commits"] == 1

    # 7) Carried P3 (flowpicked20afix2 12-25 21:36): lost resolution at the original place, plus an identical
    #    resolved block (the full -U3 hunk) added elsewhere by a later hand-made edit -> MUST stay REPORTED.
    r7, g7, _, mc7, mk7 = _new_repo("moved_block")
    base7 = [f"pre{i}" for i in range(10)] + ["base_slot"] + [f"post{i}" for i in range(10)]
    (r7 / "moved.txt").write_text("\n".join(base7) + "\n")
    g7("add", "moved.txt")
    g7("commit", "-q", "-m", "[tools] seed moved.txt")
    seed7 = g7("rev-parse", "HEAD")
    s7a = list(base7)
    s7a[10] = "side1_slot"
    s7b = list(base7)
    s7b[10] = "side2_slot"
    c7a = mc7(seed7, "b1", "moved.txt", "\n".join(s7a) + "\n", "[tools] m7-cf7a-r1: side1")
    c7b = mc7(seed7, "b2", "moved.txt", "\n".join(s7b) + "\n", "[tools] m7-cf7b-r1: side2")
    g7("checkout", "-q", "b1")
    res7 = _REAL_SUBPROCESS_RUN(["git", "merge", "--no-ff", "b2"], cwd=str(r7), capture_output=True, text=True)
    assert res7.returncode != 0
    resolved7 = list(base7)
    resolved7[10] = "approved resolution"
    (r7 / "moved.txt").write_text("\n".join(resolved7) + "\n")
    g7("add", "moved.txt")
    g7("commit", "-q", "-m", "[tools] m7-cf7-r1: resolve moved conflict")
    m7 = g7("rev-parse", "HEAD")
    g7("checkout", "-q", "mml1-2.0")
    g7("cherry-pick", "-x", c7a)
    g7("cherry-pick", "-x", "-X", "theirs", c7b)
    # Conflict site has unrelated_slot (resolution lost), but the exact -U3 resolved hunk (pre7..post2) is appended at EOF:
    forged7 = list(base7)
    forged7[7:14] = [f"replacement{i}" for i in range(7)]
    forged7.extend(resolved7[7:14])
    (r7 / "moved.txt").write_text("\n".join(forged7) + "\n")
    g7("add", "moved.txt")
    g7("commit", "-q", "-m", "[tools] m7-cf7-r1: resolve moved conflict")
    au7, _ = fr.collect_approved_unmerged(str(r7), "mml1-2.0", [mk7("mml-m7-cf7-r1", seed7, m7)], [])
    assert [x["task"] for x in au7["outer"]] == ["mml-m7-cf7-r1"]
    assert au7["outer"][0]["commits"] == 1


@pytest.mark.parametrize("failing_child", [
    "remerge-show", "ls-tree", "merge-base", "log-raw", "cat-file",
])
def test_approved_unmerged_content_fallback_children_fail_closed(failing_child, tmp_path, monkeypatch):
    """Contract (c): every new git child process in `_merge_resolution_in_base` raises CollectError on non-zero exit."""
    monkeypatch.setattr(fr.subprocess, "run", _REAL_SUBPROCESS_RUN)
    r, g, _, mc = _real_git_repo(tmp_path / "cf_child")
    lines = ["c1", "c2", "base", "c3", "c4"]
    (r / "f.txt").write_text("\n".join(lines) + "\n")
    g("add", "f.txt")
    g("commit", "-q", "-m", "[tools] seed")
    seed = g("rev-parse", "HEAD")
    s1 = ["c1", "c2", "side1", "c3", "c4"]
    s2 = ["c1", "c2", "side2", "c3", "c4"]
    ca = mc(seed, "b1", "f.txt", "\n".join(s1) + "\n", "[tools] a")
    cb = mc(seed, "b2", "f.txt", "\n".join(s2) + "\n", "[tools] b")
    g("checkout", "-q", "b1")
    assert _REAL_SUBPROCESS_RUN(["git", "merge", "--no-ff", "b2"], cwd=str(r), capture_output=True, text=True).returncode != 0
    (r / "f.txt").write_text("\n".join(["c1", "c2", "approved", "c3", "c4"]) + "\n")
    g("add", "f.txt")
    g("commit", "-q", "-m", "[tools] resolve f")
    m_sha = g("rev-parse", "HEAD")
    g("checkout", "-q", "mml1-2.0")
    g("cherry-pick", "-x", ca)
    g("cherry-pick", "-x", "-X", "theirs", cb)
    # Different line 0 so tip blob differs and merge-base + log --raw + cat-file -p all execute:
    (r / "f.txt").write_text("\n".join(["top", "c2", "approved", "c3", "c4"]) + "\n")
    g("add", "f.txt")
    g("commit", "-q", "-m", "[tools] resolve f")

    real_run = fr._run

    def fail_one(cmd, cwd=None, timeout=None, input=None):
        if failing_child == "remerge-show" and "--remerge-diff" in cmd and "--no-renames" in cmd:
            return 1, "", "fatal: remerge fail\n"
        if failing_child == "ls-tree" and "ls-tree" in cmd:
            return 1, "", "fatal: ls-tree fail\n"
        if failing_child == "merge-base" and "merge-base" in cmd:
            return 2, "", "fatal: merge-base fail\n"
        if failing_child == "log-raw" and "--raw" in cmd:
            return 1, "", "fatal: log-raw fail\n"
        if failing_child == "cat-file" and "cat-file" in cmd and "-p" in cmd:
            return 1, "", "fatal: cat-file fail\n"
        return real_run(cmd, cwd=cwd, timeout=timeout, input=input)

    monkeypatch.setattr(fr, "_run", fail_one)
    with pytest.raises(fr.CollectError):
        fr._merge_resolution_in_base(str(r), m_sha, ["mml1-2.0"])


def test_approved_unmerged_content_fallback_parsers_and_identity(tmp_path, monkeypatch):
    """Contract (a)/(b)/(e)/(f): foreign syntax refusal in remerge-diff/conflict-marker parsers,
    and subject identity check (no selection without same subject in base_refs)."""
    # Foreign syntax (e): refused forms fail closed (None)
    assert fr._parse_remerge_diff_files("") is None
    assert fr._parse_remerge_diff_files("garbage header\n") is None
    assert fr._parse_remerge_diff_files("diff --git a/foo.txt b/bar.txt\n") is None
    assert fr._parse_remerge_diff_files("diff --git a/f.txt b/f.txt\nrename from a\nrename to b\n") is None
    assert fr._parse_remerge_diff_files("diff --git a/f.txt b/f.txt\n--- a/other.txt\n+++ b/f.txt\n@@ -1 +1 @@\n-a\n+b\n") is None
    assert fr._parse_remerge_diff_files("diff --git a/f.txt b/f.txt\n--- a/f.txt\n+++ b/f.txt\n@@ -1 +1 @@\n?bad\n") is None
    assert fr._extract_hunk_checks(["-<<<<<<< a", "-x", " y"]) is None  # unclosed conflict
    assert fr._extract_hunk_checks(["-=======", "-x"]) is None  # unexpected mid marker
    assert fr._extract_hunk_checks(["-<<<<<<< a", "-x", "->>>>>>> b"]) is None  # missing =======

    # Identity (a): merge with matching blob in integration but DIFFERENT subject is NOT selected by content fallback
    monkeypatch.setattr(fr.subprocess, "run", _REAL_SUBPROCESS_RUN)
    r, g, _, mc = _real_git_repo(tmp_path / "subj_id")
    (r / "shared.txt").write_text("base\n")
    g("add", "shared.txt")
    g("commit", "-q", "-m", "[tools] seed")
    seed = g("rev-parse", "HEAD")
    ca = mc(seed, "b1", "shared.txt", "side1\n", "[tools] a")
    cb = mc(seed, "b2", "shared.txt", "side2\n", "[tools] b")
    g("checkout", "-q", "b1")
    assert _REAL_SUBPROCESS_RUN(["git", "merge", "--no-ff", "b2"], cwd=str(r), capture_output=True, text=True).returncode != 0
    (r / "shared.txt").write_text("approved resolution\n")
    g("add", "shared.txt")
    g("commit", "-q", "-m", "[tools] m7-id-r1: original subject")
    m_sha = g("rev-parse", "HEAD")
    g("checkout", "-q", "mml1-2.0")
    g("cherry-pick", "-x", ca)
    g("cherry-pick", "-x", "-X", "theirs", cb)
    (r / "shared.txt").write_text("approved resolution\n")
    g("add", "shared.txt")
    g("commit", "-q", "-m", "[tools] m7-id-r1: DIFFERENT subject")
    rp = tmp_path / "subj_id" / "rev.md"
    rp.write_text(f"# Review\n\nReviewed `{seed}..{m_sha}`.\nVERDICT: APPROVE\n")
    tasks = [review("mml-m7-id-r1-rev", "mml-m7-id-r1", "approve", NOW - 10 * H, report=str(rp))[0]]
    au, _ = fr.collect_approved_unmerged(str(r), "mml1-2.0", tasks, [])
    assert [x["task"] for x in au["outer"]] == ["mml-m7-id-r1"]
    assert au["outer"][0]["commits"] == 1


def test_approved_unmerged_accepted_for_12h_holds_across_age_tick_and_other_tips(tmp_path):
    """m7-neonsmall20g: real retro_log rows (12-25 23:31:33 and 23:46:07,
    'approved_unmerged_hours mml-m7-flickfix1-r1 ACCEPTED for 12h') must hold at 00:48 when the elapsed
    age ticks (3d3h -> 3d4h) and other approved tips change the total counts; must still repeat after 12h
    or when the oldest tip's reviewed revision changes."""
    t_alert = 1798268400.0  # 2026-12-25 23:00:00
    t_acc1 = t_alert + 31 * 60 + 33   # 23:31:33
    t_acc2 = t_alert + 46 * 60 + 7    # 23:46:07
    t_check = t_alert + 108 * 60      # 00:48:00 (within 12h)
    t_after = t_acc2 + 12 * 3600 + 60  # past 12h
    key = "approved_unmerged_hours"
    subj = "mml-m7-flickfix1-r1"
    orig_text = "3 approved tip(s) unmerged (12 commit(s)), oldest mml-m7-flickfix1-r1 (f57a022a2) approved 3d3h ago (limit 6h)"
    later_text = "4 approved tip(s) unmerged (13 commit(s)), oldest mml-m7-flickfix1-r1 (f57a022a2) approved 3d4h ago (limit 6h)"
    new_rev_text = "4 approved tip(s) unmerged (13 commit(s)), oldest mml-m7-flickfix1-r1 (999999999) approved 3d4h ago (limit 6h)"

    store = fr.flowstore.FlowStore.open_rw(tmp_path / "flow.db")
    try:
        with store.transaction():
            store.stage_run(t_alert, 6, "{}", {}, [(key, subj, orig_text)],
                            lambda _inf: ([(key, subj, orig_text)], {(key, subj): "new"}), 30)
            store.add_retro_row(t_acc1, "2026-12-25", "alert", None, "", "", "",
                                "approved_unmerged_hours mml-m7-flickfix1-r1 ACCEPTED for 12h")
            store.add_retro_row(t_acc2, "2026-12-25", "alert", None, "", "", "",
                                "approved_unmerged_hours mml-m7-flickfix1-r1 ACCEPTED for 12h")
        in_force = {(key, subj): t_alert}

        # 1) Within 12h (00:48), with both NdNh age tick (3d3h -> 3d4h) and changed other-tip counts (3/12 -> 4/13): HELD
        alerts = [(key, subj, later_text)]
        acc = fr.accepted_alerts(store, alerts, {}, t_check, 6)
        assert acc[(key, subj)][1] is True and acc[(key, subj)][2] == 12.0
        new, kinds = fr.new_alerts(alerts, in_force, t_check, 6, accepted=acc, accepted_hours=6)
        assert new == [] and kinds[(key, subj)] == "hold"

        # 2) Nearest case: same oldest task, DIFFERENT reviewed revision -> REPEATS immediately
        alerts_new_rev = [(key, subj, new_rev_text)]
        acc_nr = fr.accepted_alerts(store, alerts_new_rev, {}, t_check, 6)
        assert acc_nr[(key, subj)][1] is False
        new_nr, kinds_nr = fr.new_alerts(alerts_new_rev, in_force, t_check, 6, accepted=acc_nr, accepted_hours=6)
        assert len(new_nr) == 1 and kinds_nr[(key, subj)] == "repeat"

        # 3) Nearest case: after 12h window expires -> REPEATS
        acc_exp = fr.accepted_alerts(store, alerts, {}, t_after, 6)
        new_exp, kinds_exp = fr.new_alerts(alerts, in_force, t_after, 6, accepted=acc_exp, accepted_hours=6)
        assert len(new_exp) == 1 and kinds_exp[(key, subj)] == "repeat"
    finally:
        store.close()


def test_explicit_abbreviated_review_pair(tmp_path):
    r, _ = review("mml-m7-xboxsample20a-r1-review", "mml-m7-xboxsample20a-r1", "changes", NOW - H,
                  report="/repo/.team/m7-xboxsample20a-r1-review.md")
    r["started"] = NOW - H - 10 * M
    brief = tmp_path / "other-task.md"
    follow = dict(task("mml-m7-xboxsample20b-r1"), created=NOW - H + 106, brief=str(brief))
    line = "Follow-up of m7-xboxsample20a (read .team/m7-xboxsample20a-r1-report.md and -r1-review.md)."
    for wrong in ("", line.replace("of m7-xboxsample20a", "of m7-other"), line.replace("-r1-report", "-r2-report"),
                  line.replace("-r1-review", "-r2-review"), line.split(" and ")[0], line.replace("r1", "r2")):
        brief.write_text(wrong)
        assert fr.unhandled_reviews([r, follow], [], NOW, 20, 24) == [r]
    brief.write_text(line)
    assert fr.unhandled_reviews([follow, r], [], NOW, 20, 24) == []
    assert fr.unhandled_reviews([r, dict(follow, created=r["started"])], [], NOW, 20, 24) == [r]
    other = dict(r, report="other-review.md")
    assert fr.unhandled_reviews([other, follow], [], NOW, 20, 24) == [other]


def test_identical_review_header():
    line = "Reviewed `/home/chris/MML1-farmhits`, branch `farmhits`, at `95fefc0aac2d58223672ce5abcb048a066924faf`. BASE and TIP are identical;"
    assert fr.parse_review_range(line + " external scripts\n40 ... parts")[0] == "empty"
    for wrong in (line[:-5], line.replace("are", "are not"), line.replace("95fe", "xxx"),
                  line.replace("Reviewed", "Compared"), line + "\nRange: incomplete"):
        assert fr.parse_review_range(wrong)[0] == "unreadable"
    assert fr.parse_review_range(line + "\nRange: 1234567..abcdef0")[0] == "ranges"


@pytest.mark.parametrize("resolution,expected", [("resolution", 1), ("lost", 2), ("docs/claims.md", 1)])
def test_explicit_shared_range(tmp_path, monkeypatch, resolution, expected):
    monkeypatch.setenv("MML_INTEGRATION_BRANCH", "mml1-2.0")
    monkeypatch.setattr(fr.subprocess, "run", _REAL_SUBPROCESS_RUN)
    repo, g, base, commit = _real_git_repo(tmp_path)
    commit(base, "integration", "other", "other", "integration work")
    g("branch", "-f", "mml1-2.0", "HEAD")
    commit(base, "lane", "docs/claims.md", "claim", "claim")
    g("merge", "--no-commit", "--no-ff", "mml1-2.0")
    (repo / resolution).write_text("resolution")
    g("add", resolution)
    g("commit", "-m", "Merge branch 'mml1-2.0' into lane")
    g("commit", "--allow-empty", "-m", "[docs] m7-other r1: merge explanation")
    (repo / "docs/claims.md").write_text("release")
    (repo / "lost").write_text("real unmerged work")
    g("add", "docs/claims.md", "lost")
    g("commit", "-m", "[docs] m7-example r1: claim and work")
    tip = g("rev-parse", "HEAD")
    path = tmp_path / "coder.md"
    coder = task("mml-m7-example-r1", report=str(path))
    rpt = tmp_path / "review.md"
    rpt.write_text(f"Range: {base}..{tip}")
    r, _ = review("mml-m7-example-r1-review", coder["id"], "approve", NOW - H, report=str(rpt))
    declaration = (f"Review range: `{base}..{tip}`\nOther tasks' commits and merges of `mml1-2.0` lie in that range. "
                   "This task's own commits are those with `m7-example r1` in the subject: git log")

    def count():
        return fr.collect_approved_unmerged(repo, "mml1-2.0", [r, coder], [])[0]["commits"]

    before_decl = 2 if resolution == "docs/claims.md" else 3
    assert count() == before_decl
    for wrong in (declaration.replace(base, tip), declaration.replace(tip, base), declaration.replace("r1", "r2"),
                  declaration.replace("example", "other"), declaration.replace("mml1-2.0", "other"),
                  declaration[:100], declaration * 2):
        path.write_text(wrong)
        assert count() == before_decl
    path.write_text(declaration)
    assert count() == expected

    # A second approved lane has another commit on its open tip. Both
    # lookups of that tip still need the revision map after merge scoping.
    second = commit(base, "second", "second.txt", "approved", "second task")
    pending = commit(second, "pending", "pending.txt", "pending", "pending work")
    report = tmp_path / "second.md"
    report.write_text(f"Range: {base}..{second}")
    other = task("mml-m7-second-r1")
    approved, _ = review("mml-m7-second-r1-review", other["id"], "approve", NOW, report=str(report))
    tips = [{"state": "open", "rev": pending}]
    result, revisions = fr.collect_approved_unmerged(
        repo, "mml1-2.0", [r, coder, approved, other], tips, [pending])
    assert not result["unreadable"]
    assert revisions == {r["id"]: tip, approved["id"]: second}
    assert {row["task"]: row["commits"] for row in result["outer"]} == {coder["id"]: expected, other["id"]: 1}
    assert result["unmerged_commits_total"] == expected + 2
    real = fr._git

    def failed(repo, *args):
        if "--grep=m7-example r1" in args:
            return 1, ""
        return real(repo, *args)

    monkeypatch.setattr(fr, "_git", failed)
    with pytest.raises(fr.CollectError, match="task paths"):
        count()


@pytest.mark.parametrize("line", ["refs/heads/main short", "refs/tags/v1 " + "a" * 40])
def test_frozen_origin_bad_ref(monkeypatch, line):
    monkeypatch.setattr(fr, "_git", lambda *a: (0, line))
    with pytest.raises(fr.CollectError, match="for-each-ref"):
        fr._git_branch_refs(".", "mml1-2.0")


@pytest.mark.parametrize("prefix", ["mml1", "other-project"])
def test_frozen_origin_ancestry(tmp_path, monkeypatch, prefix):
    monkeypatch.setattr(fr.subprocess, "run", _REAL_SUBPROCESS_RUN)
    repo, git, base, commit = _real_git_repo(tmp_path)
    tip = commit(base, "fix", "reader", "new", "[pc] Read split or joined raw CUE tracks (m7-rel105a)")
    release = commit(tip, "release", "notice", "info", "[docs] Explain raw track files")
    git("branch", "-f", f"{prefix}-2.0", base)
    git("branch", f"{prefix}-1.0", base)
    git("branch", f"origin/{prefix}-1.0", tip)  # misleading local name
    report = tmp_path / "review.md"
    report.write_text(f"Range: {base}..{tip}")
    r = review("rel-review", "mml-m7-rel105a-r1", "approve", NOW - 9 * H, report=str(report))[0]

    def alerts(branch=f"{prefix}-2.0"):
        au, _ = fr.collect_approved_unmerged(repo, branch, [r], [])
        assert not au["unreadable"]
        return keys(run(data(approved_unmerged=au))[1])

    assert alerts() == ["approved_unmerged_hours"]
    tracking = f"refs/remotes/origin/{prefix}-1.0"
    git("branch", f"{prefix}-2.1", base)
    git("update-ref", tracking, release)
    assert alerts() == []
    assert alerts(f"{prefix}-2.1") == ["approved_unmerged_hours"]
    git("update-ref", tracking, base)
    assert alerts() == ["approved_unmerged_hours"]


@pytest.mark.parametrize("state", ["failed", "cancelled", "missing", "chain", "running", "changes",
                                   "queued", "ready", "parked", "done", "claim", "mixed", "cycle", "merge"])
@pytest.mark.parametrize("fix_state", ["queued", "ready"])
def test_followup_servbot_blockers(sbq, state, fix_state, tmp_path, monkeypatch):
    monkeypatch.setenv("SERVBOT_DB", str(tmp_path / "servbot.db"))
    sbq.add("r", state="done", role="review", of="code-r1", started=NOW - 2 * H,
            finished=NOW - H, note="VERDICT: CHANGES REQUESTED")
    if state == "chain":
        sbq.add("dep", deps=["r"])
    elif state == "cycle":
        sbq.add("dep", deps=["codefix1-r1"])
    elif state == "claim":
        sbq.add("dep", state="running", claims=["tools/flowreport.py"])
    elif state in ("mixed", "merge"):
        sbq.add("dep", state="running")
    elif state != "missing":
        sbq.add("dep", state="done" if state == "changes" else state, role="review",
                note="VERDICT: CHANGES REQUESTED" if state == "changes" else None)
    sbq.add("codefix1-r1", state=fix_state, created=NOW - M, deps=["dep"])

    if state == "claim":
        sbq.set("codefix1-r1", deps="[]", claims='["tools/flowreport.py"]')
    elif state == "mixed":
        sbq.set("codefix1-r1", deps='["dep", "r"]')
    elif state == "merge":
        sbq.set("codefix1-r1", merged_deps='["missing"]')

    def outstanding(label):
        d, _ = _collect_latency(tmp_path / label, monkeypatch, [], sbq.tasks()[::-1], {}, queue="mml")
        return [r["id"] for r in d["unhandled_reviews"]]

    live = state in ("queued", "ready", "running", "parked", "done", "claim")
    assert outstanding("held") == ([] if live else ["r"])
    if state == "running" or (state == "claim" and fix_state == "queued"):
        assert "codefix1-r1" not in sbq.runnable()
    sbq.set("codefix1-r1", deps="[]", merged_deps="[]", claims="[]")
    assert outstanding("free") == []


@pytest.mark.parametrize("tip_state,dep_state,live", [
    (None, "done", False),
    ("dropped", "done", False),
    ("superseded", "done", False),
    ("open", "done", True),
    ("merged", "done", True),
    (None, "running", True),
    (None, "parked", True),
    (None, "failed", False),
    (None, "cancelled", False),
])
def test_followup_merged_dep_tip_states(sbq, tip_state, dep_state, live, tmp_path, monkeypatch):
    monkeypatch.setenv("SERVBOT_DB", str(tmp_path / "servbot.db"))
    monkeypatch.setattr(fr.subprocess, "run", _REAL_SUBPROCESS_RUN)
    repo, _git, base, commit = _real_git_repo(tmp_path / "gitrepo")
    tip_rev = commit(base, "lane1", "dep.txt", "work", "dep work")
    cfg = tmp_path / "servbot.yaml"
    cfg.write_text(f"root: {repo}\ngit:\n  base: mml1-2.0\n  report_rev: 'Tested:\\s+([0-9a-f]{{40}})'\n")
    sbq.db.execute("UPDATE queues SET config=? WHERE name='mml'", (str(cfg),))
    sbq.add("r", state="done", role="review", of="code-r1", started=NOW - 2 * H,
            finished=NOW - H, note="VERDICT: CHANGES REQUESTED")
    sbq.add("dep", state=dep_state, role="code", finished=NOW - H if dep_state == "done" else None)
    if tip_state is not None:
        import servbot.tips as sb_tips
        sb_tips.ensure(sbq.servbot)
        sbq.db.execute(
            "INSERT INTO tips (id, queue, lane, rev, title, tasks, fixes, state, contained, created) "
            "VALUES ('t1', 'mml', 'lane1', ?, 'tip', ?, '[]', ?, '[]', ?)",
            (tip_rev, json.dumps(["dep"]), tip_state, NOW - H),
        )
    sbq.add("codefix1-r1", state="queued", created=NOW - M, merged_deps='["dep"]')
    d, _ = _collect_latency(tmp_path / "run", monkeypatch, [], sbq.tasks(), {}, queue="mml")
    assert [r["id"] for r in d["unhandled_reviews"]] == ([] if live else ["r"])


@pytest.mark.parametrize("tip_state,live", [
    (None, False),
    ("dropped", False),
    ("open", True),
    ("merged", True),
])
def test_followup_code_dep_not_on_base(sbq, tip_state, live, tmp_path, monkeypatch):
    monkeypatch.setenv("SERVBOT_DB", str(tmp_path / "servbot.db"))
    monkeypatch.setattr(fr.subprocess, "run", _REAL_SUBPROCESS_RUN)
    repo, _git, base, commit = _real_git_repo(tmp_path / "gitrepo")
    tip_rev = commit(base, "lane1", "dep.txt", "work", "dep work")
    cfg = tmp_path / "servbot.yaml"
    cfg.write_text(f"root: {repo}\ngit:\n  base: mml1-2.0\n  report_rev: 'Tested:\\s+([0-9a-f]{{40}})'\n")
    sbq.db.execute("UPDATE queues SET config=? WHERE name='mml'", (str(cfg),))
    sbq.add("r", state="done", role="review", of="code-r1", started=NOW - 2 * H,
            finished=NOW - H, note="VERDICT: CHANGES REQUESTED")
    sbq.add("dep", state="done", role="code", lane="lane1", finished=NOW - H)
    if tip_state is not None:
        import servbot.tips as sb_tips
        sb_tips.ensure(sbq.servbot)
        sbq.db.execute(
            "INSERT INTO tips (id, queue, lane, rev, title, tasks, fixes, state, contained, created) "
            "VALUES ('t1', 'mml', 'lane1', ?, 'tip', '[]', '[]', ?, ?, ?)",
            (tip_rev, tip_state, json.dumps(["dep"]), NOW - H),
        )
    sbq.add("codefix1-r1", state="queued", created=NOW - M, deps=["dep"])
    d, _ = _collect_latency(tmp_path / "run", monkeypatch, [], sbq.tasks(), {}, queue="mml")
    assert [r["id"] for r in d["unhandled_reviews"]] == ([] if live else ["r"])


@pytest.mark.parametrize("pr_state,live", [("pending", True), ("retry", True), ("failed", False), ("config", False)])
def test_followup_prereview_hold_states(sbq, pr_state, live, tmp_path, monkeypatch):
    monkeypatch.setenv("SERVBOT_DB", str(tmp_path / "servbot.db"))
    sbq.add("r", state="done", role="review", of="code-r1", started=NOW - 2 * H,
            finished=NOW - H, note="VERDICT: CHANGES REQUESTED")
    sbq.add("dep", state="done", role="code", finished=NOW - H)
    sbq.db.execute("INSERT INTO prereview (task, state, tries, exit, updated) VALUES ('dep', ?, 1, 1, ?)", (pr_state, NOW - M))
    sbq.add("codefix1-r1", state="queued", created=NOW - M, deps=["dep"])
    d, _ = _collect_latency(tmp_path / "run", monkeypatch, [], sbq.tasks(), {}, queue="mml")
    assert [r["id"] for r in d["unhandled_reviews"]] == ([] if live else ["r"])


def test_followup_unknown_blocker_fails_closed(sbq, tmp_path, monkeypatch):
    monkeypatch.setenv("SERVBOT_DB", str(tmp_path / "servbot.db"))
    sbq.add("r", state="done", role="review", of="code-r1", started=NOW - 2 * H,
            finished=NOW - H, note="VERDICT: CHANGES REQUESTED")
    sbq.add("codefix1-r1", state="queued", created=NOW - M)
    core = fr.servbot_core()
    real_blockers = core.blockers
    monkeypatch.setattr(core, "blockers", lambda db, t, held=None: ["unexpected servbot hold"] if t["id"] == "codefix1-r1" else real_blockers(db, t, held))
    d, _ = _collect_latency(tmp_path / "run", monkeypatch, [], sbq.tasks(), {}, queue="mml")
    assert [r["id"] for r in d["unhandled_reviews"]] == ["r"]


def test_followup_dispatch_snapshot(tmp_path, monkeypatch):
    r = review("r", "code-r1", "changes", NOW - H)[0]
    fix = dict(task("code-r2", state="queued"), created=NOW - M)
    for i, available in enumerate([None, {}, {"code-r20": NOW}, {"code-r2": NOW}]):
        monkeypatch.setattr(fr, "servbot_runnable", lambda *args, **kw: available)
        d, _ = _collect_latency(tmp_path / str(i), monkeypatch, [], [fix, r], {})
        assert d["unhandled_reviews"] == ([] if i == 3 else [r])


def test_disabled_hosts_episode(env, monkeypatch, capsys):
    review_row = review("r", "code", "changes", NOW - H)[0]
    tip = open_tip(1, status="ready")
    tip["tips"][0]["job"] = "j1"
    d = data(tasks=[task("p", state="parked", started=NOW - 4 * H), coder_task("q"), review_row],
             jobs=[dict(id="j1", task="tip", state="done", finished=NOW - H),
                   dict(id="j2", task="p", state="open", created=NOW - 3 * H)],
             coders=CODERS[:1], unhandled_reviews=[review_row], **tip)
    env["state"]["data"] = d
    disabled = REAL_MJS_HOSTS.replace("online", "disabled")
    hosts = disabled

    def answer(cmd, **kwargs):
        if cmd[:2] == ["mjs", "hosts"]:
            return 0, hosts, ""
        if cmd[:2] == ["mjs", "ls"]:
            return 0, "[]", ""
        raise AssertionError(cmd)

    monkeypatch.setattr(fr, "_run", answer)
    d["mjs_load"] = fr.collect_mjs_load()
    assert fr.main(at(env, NOW)) == 1
    out = capsys.readouterr().out
    assert out.count("ALERT ") == 1 and "ALERT mjs_outage mjs: MJS outage" in out
    expected = ["coder_idle_minutes", "lane_parked_minutes", "review_changes_unhandled", "tip_ready_minutes"]
    assert all(key in out for key in expected)
    assert fr.main(at(env, NOW + M)) == 0
    capsys.readouterr()
    for state in ("offline", "online", "draining", "paused", "down"):
        hosts = disabled.replace("disabled   native", state + "   native")
        d["mjs_load"] = fr.collect_mjs_load()
        assert keys(run(d)[1]) == expected
    assert fr.main(at(env, NOW + 2 * M)) == 1
    out = capsys.readouterr().out
    assert all("ALERT " + key in out for key in expected)
    d["mjs_load"] = {"slots": fr.parse_mjs_hosts(disabled)}
    d["active_merge"] = {"since": NOW - 5 * H, "revs": ["abcdef123456"]}
    assert keys(run(d)[1]) == ["mjs_outage", "tip_ready_minutes"]


@pytest.mark.parametrize("rc,hosts", [(1, REAL_MJS_HOSTS), (0, ""), (0, "HOST STATE RUNTIME SLOTS\n"),
                                      (0, "HOST STATE RUNTIME SLOTS\na disabled farm 0/1\n\nb online docker 0/1"),
                                      (0, REAL_MJS_HOSTS.replace("online", "disabled") + "(mjsd is not running)\n"),
                                      (0, REAL_MJS_HOSTS.replace("online", "unknown")),
                                      (0, "HOST STATE RUNTIME SLOTS\na disabled farm 0/1\na disabled farm 0/1")])
def test_host_gap_keeps_alerts(monkeypatch, rc, hosts):
    monkeypatch.setattr(fr, "_run", lambda cmd, **kw: (rc, hosts, "") if cmd[1] == "hosts" else (0, "[]", ""))
    load = fr.collect_mjs_load()
    assert load["slots_error"]
    f, alerts = run(data(mjs_load=load, coders=CODERS[:1]))
    assert keys(alerts) == ["coder_starved_minutes"]
    assert "GAP MJS:" in fr.render_md(f, alerts, NOW)


def test_host_gap_keeps_alerts_on_failed_job_list(monkeypatch):
    hosts = REAL_MJS_HOSTS.replace("online", "disabled")
    monkeypatch.setattr(fr, "_run", lambda cmd, **kw: (0, hosts, "") if cmd[1] == "hosts" else (1, "", ""))
    load = fr.collect_mjs_load()
    assert load["waits_error"] == "exit 1"
    f, alerts = run(data(mjs_load=load, coders=CODERS[:1]))
    assert keys(alerts) == ["coder_starved_minutes"]
    assert "GAP MJS:" in fr.render_md(f, alerts, NOW)


def test_followup_documentation():
    for path in ("config/flowreport.yaml", "tools/orch/README.md", "docs/commands/orch.md"):
        row = next(line for line in (ROOT / path).read_text().splitlines()
                   if "no unblocked follow-up (queue" in line)
        assert "failed, cancelled, missing or CHANGES dependencies disqualify queued and ready fixes" in row


@pytest.mark.parametrize("disabled", [True, False])
@pytest.mark.parametrize("stall", ["review", "tip", "starved", "parked"])
def test_outage_watchdog(env, monkeypatch, disabled, stall):
    r = review("r", "code", "changes", NOW - H)[0]
    d = {"review": data(tasks=[r], unhandled_reviews=[r]),
         "tip": stalled_tip(),
         "starved": data(coders=CODERS[:1], tasks=[done_on("mml-coder2", NOW - H)]),
         "parked": data(tasks=[task("p", state="parked", started=NOW - 4 * H)],
                        jobs=[{"id": "j1", "task": "p", "state": "open", "created": NOW - 4 * H}],
                        parked_at={"p": NOW - 4 * H})}[stall]
    d["last_poll"] = NOW - 5 * H
    hosts = REAL_MJS_HOSTS.replace("online", "disabled") if disabled else REAL_MJS_HOSTS
    d["mjs_load"] = {"slots": fr.parse_mjs_hosts(hosts)}
    if stall == "parked":
        _, alerts = run(d)
        assert keys(alerts) == (["mjs_outage"] if disabled else ["lane_parked_minutes"])
        assert "parked" in alerts[0][2]
    env["state"]["data"] = d
    actions = []
    check = fr.orchwatch.check

    def record(*args, **kwargs):
        actions.append(check(*args, **kwargs))
        return actions[-1]

    monkeypatch.setattr(fr.orchwatch, "check", record)
    for minutes in (0, 10, 20):
        assert fr.main(at(env, NOW + minutes * M) + ["--notify-agent", "mml-orchestrator"]) in (0, 1)
    assert actions == (["quiet"] * 3 if stall == "parked" else ["prompted", "notified", "waiting"])
    assert [c[1] for c in watchdog_calls(env)] == ([] if stall == "parked" else ["agent", "notification"])


def test_outage_join(env, capsys):
    hosts = REAL_MJS_HOSTS.replace("online", "disabled")
    reviews = [review(k, k + "-code", "changes", NOW - H)[0] for k in ("r", "r2")]
    d = data(tasks=reviews, mjs_load={"slots": fr.parse_mjs_hosts(hosts)})
    env["state"]["data"] = d
    for minute, (members, expected) in enumerate([([0], 1), ([0, 1], 1), ([1, 0], 0),
                                                  ([1], 0), ([0, 1], 1), ([0, 1], 0)]):
        d["unhandled_reviews"] = [reviews[i] for i in members]
        assert fr.main(at(env, NOW + minute * M)) == expected, minute
        out = capsys.readouterr().out
        assert out.count("ALERT ") == out.count("ALERT mjs_outage mjs:") == expected
        if expected:
            for i in members:
                assert "review_changes_unhandled " + reviews[i]["id"] in out


def test_queue_below_acceptance_holds_across_clears_parks_and_task_switches(env, capsys):
    """m7-flowmute20a #1: replay of 2026-12-29 live sequence for gemini-4-neon.
    A timed ACCEPTED disposition must hold across park/clear/reappear cycles and parked-coder list changes,
    while coder_starved_minutes, another model, a changed enabled count, and expiry still alert."""
    neon = {"pane": "mml-coder4", "lane": "lane4", "model": "gemini-4-neon", "kind": "agy",
            "worktrees": ["/home/u/MML1-lane4"], "never": "orchestrator"}
    opus = dict(CODERS[0])
    parked_other = dict(coder_task("mml-m7-limits60x20afix1-r1", state="parked", model="opus"), pane="mml-coder")
    parked_job = {"id": "j100", "task": "mml-m7-limits60x20afix1-r1", "state": "open", "created": NOW - H}

    def neon_running(tid, extra_tasks=(), extra_jobs=(), coders=(neon,)):
        return data(
            coders=list(coders),
            tasks=[dict(coder_task(tid, state="running", model="gemini-4-neon", lane="lane4"), pane="mml-coder4"), *extra_tasks],
            jobs=list(extra_jobs),
            agent_states={c["pane"]: agent_rec(c) for c in coders},
        )

    def qb_fired(t):
        fr.main(at(env, t))
        return "ALERT coder_type_queue_below" in capsys.readouterr().out

    # 07:30: coder_type_queue_below gemini-4-neon fires [new]
    env["state"]["data"] = neon_running("mml-m7-neonsmall20k-r1")
    assert qb_fired(NOW)
    # 07:31: orchestrator accepts for 24h
    add_acceptance(env, NOW + M, "coder_type_queue_below gemini-4-neon ACCEPTED for 24h: one task at a time, day's share (neon_add.py)")
    # 07:45: coder4 parks on a live job -> alert clears
    env["state"]["data"] = data(
        coders=[neon],
        tasks=[dict(coder_task("mml-m7-neonsmall20k-r1", state="parked", model="gemini-4-neon", lane="lane4"), pane="mml-coder4")],
        jobs=[{"id": "j101", "task": "mml-m7-neonsmall20k-r1", "state": "open", "created": NOW + 10 * M}],
        agent_states={"mml-coder4": agent_rec(neon)},
    )
    assert not qb_fired(NOW + 15 * M)
    # 08:00: coder4 resumes (and other coders' parked list changes) -> MUST stay quiet
    env["state"]["data"] = neon_running("mml-m7-neonsmall20k-r1", [parked_other], [parked_job])
    assert not qb_fired(NOW + 30 * M)
    # 09:15: coder4 is truly idle without a task -> coder_starved_minutes MUST fire as its own alert
    env["state"]["data"] = data(
        coders=[neon],
        tasks=[done_on("mml-coder4", NOW + 80 * M, model="gemini-4-neon", id="mml-m7-rel20dry-r1")],
        agent_states={"mml-coder4": agent_rec(neon)},
    )
    fr.main(at(env, NOW + 105 * M))
    out_starved = capsys.readouterr().out
    assert "ALERT coder_starved_minutes mml-coder4:" in out_starved
    assert "ALERT coder_type_queue_below" not in out_starved
    # 09:16: disposition written while coder_type_queue_below is cleared still applies
    add_acceptance(env, NOW + 106 * M, "coder_type_queue_below gemini-4-neon ACCEPTED for 24h: next one after wingate20a")
    # 09:30: coder4 starts wingate20a -> MUST stay quiet
    env["state"]["data"] = neon_running("mml-m7-wingate20a-r1")
    assert not qb_fired(NOW + 120 * M)
    # 10:00: clears again, 11:00: reappears -> MUST stay quiet
    env["state"]["data"] = data(coders=[neon], tasks=[], agent_states={"mml-coder4": agent_rec(neon)})
    assert not qb_fired(NOW + 150 * M)
    env["state"]["data"] = neon_running("mml-m7-wingate20a-r1", [parked_other], [parked_job])
    assert not qb_fired(NOW + 210 * M)
    # Planted opposite 1: another coder model (opus) is NOT muted by gemini-4-neon's acceptance
    env["state"]["data"] = neon_running(
        "mml-m7-wingate20a-r1",
        [dict(coder_task("mml-m7-opus1-r1", state="running", model="opus"), pane="mml-coder2")],
        coders=(neon, opus),
    )
    fr.main(at(env, NOW + 225 * M))
    out_other = capsys.readouterr().out
    assert "ALERT coder_type_queue_below opus:" in out_other
    assert "ALERT coder_type_queue_below gemini-4-neon" not in out_other
    # Planted opposite 2: after 24h from 09:16 (NOW + 106m + 24h + 1m), gemini-4-neon MUST come back
    env["state"]["data"] = neon_running("mml-m7-wingate20a-r1")
    assert qb_fired(NOW + 106 * M + 24 * H + M)
    # And 30m later it repeats on the normal cadence (never re-muted for another 24h)
    assert qb_fired(NOW + 106 * M + 24 * H + 32 * M)


def test_claim_only_merge_and_ordinary_commits_never_count_as_unmerged(tmp_path, monkeypatch):
    """m7-flowmute20a #3: an ordinary commit or 2-parent merge touching ONLY docs/claims.md never counts
    as unmerged work; touching docs/claims.md plus any other file MUST still fire approved_unmerged_hours."""
    monkeypatch.setattr(fr.subprocess, "run", _REAL_SUBPROCESS_RUN)
    repo, g, base, commit = _real_git_repo(tmp_path)
    commit(base, "mml1-2.0", "base.txt", "v2\n", "integration update")
    # Case 1: 2-parent merge whose --remerge-diff touches ONLY docs/claims.md (even at the reviewed tip)
    c1 = commit(base, "br-claim-merge", "docs/claims.md", "| lane | scope | live |\n", "[docs] m7-cm r1: claim")
    g("merge", "--no-commit", "--no-ff", "mml1-2.0")
    (repo / "docs/claims.md").write_text("| lane | scope | released |\n")
    g("add", "docs/claims.md")
    g("commit", "-m", "Merge branch 'mml1-2.0' into br-claim-merge")
    tip_claim_merge = g("rev-parse", "HEAD")
    rpt1 = tmp_path / "r1.md"
    rpt1.write_text(f"Range: {base}..{tip_claim_merge}\n")
    rev1 = review("mml-m7-cm-r1-review", "mml-m7-cm-r1", "approve", NOW - 9 * H, report=str(rpt1))[0]
    au1, _ = fr.collect_approved_unmerged(repo, "mml1-2.0", [rev1], [])
    assert not au1["unreadable"] and au1["outer"] == [] and au1["commits"] == 0
    assert keys(run(data(approved_unmerged=au1))[1]) == []

    # Planted opposite: 2-parent merge whose --remerge-diff touches docs/claims.md AND a real file -> MUST alert
    g("checkout", "-b", "br-real-merge", c1)
    g("merge", "--no-commit", "--no-ff", "mml1-2.0")
    (repo / "docs/claims.md").write_text("| lane | scope | released |\n")
    (repo / "real.c").write_text("int x = 1;\n")
    g("add", "docs/claims.md", "real.c")
    g("commit", "-m", "Merge branch 'mml1-2.0' into br-real-merge")
    tip_real_merge = g("rev-parse", "HEAD")
    rpt2 = tmp_path / "r2.md"
    rpt2.write_text(f"Range: {base}..{tip_real_merge}\n")
    rev2 = review("mml-m7-rm-r1-review", "mml-m7-rm-r1", "approve", NOW - 9 * H, report=str(rpt2))[0]
    au2, _ = fr.collect_approved_unmerged(repo, "mml1-2.0", [rev2], [])
    assert not au2["unreadable"] and len(au2["outer"]) == 1 and au2["commits"] == 1
    assert keys(run(data(approved_unmerged=au2))[1]) == ["approved_unmerged_hours"]


def test_task_pane_idle_skips_agy_background_task_footer():
    """m7-flowmute20a #2: flowreport's task_pane_idle_minutes also treats an agy footer with
    a running background task as waiting, while a truly done silent agy pane still alerts."""
    footer_running = (
        "────────────────────────────────────────────────────────────────────────────────────────\n"
        ">\n"
        "────────────────────────────────────────────────────────────────────────────────────────\n"
        "1 task(s)                                                    auto · Gemini Neon · medium\n"
        "run_command: make pc-test ... running\n"
    )
    footer_done = (
        "────────────────────────────────────────────────────────────────────────────────────────\n"
        ">\n"
        "────────────────────────────────────────────────────────────────────────────────────────\n"
        "esc to cancel                                                auto · Gemini Neon · medium\n"
    )
    t = dict(coder_task("mml-m7-rel20dry-r1", state="running", model="gemini-4-neon", lane="lane4"), pane="mml-coder4")
    pane = {"pane_id": "%4", "name": "mml-coder4", "terminal_id": "t4", "state_change_seq": 1,
            "agent_status": "done", "visible": footer_running}
    prev = {"mml-m7-rel20dry-r1": {"identity": ["%4", "t4", 1, t["started"], None], "since": NOW - 31 * M}}
    _, alerts_wait = fr.compute(data(tasks=[t], idle_panes=[pane]), NOW, TH, previous_panes=prev)
    assert "task_pane_idle_minutes" not in keys(alerts_wait)
    pane_done = dict(pane, visible=footer_done)
    _, alerts_done = fr.compute(data(tasks=[t], idle_panes=[pane_done]), NOW, TH, previous_panes=prev)
    assert "task_pane_idle_minutes" in keys(alerts_done)


# --- m7-flowfix20a: eight false alarms (failing-before-repair probes + true-alarm & contract tests) ------------------------------

def test_flowfix20a_case4_accepted_for_nh_ignores_pane_in_disposition_and_text_list(tmp_path):
    """Case 4: ACCEPTED for Nh holds when a pane is named in the disposition text or when a job/status list in the alert text
    changes; ACCEPTED until changed still ends when the underlying cause changes."""
    # 4a: real 12-30 retro row naming coder1 in its reason text must still accept (review_changes_unhandled, subject)
    row = ("review_changes_unhandled mml-m7-fsrlive20a-r1-review ACCEPTED for 12h: "
           "its fix round m7-fsrlive20afix1 is running on coder1, at its tip gate 261230-043613-5e0d4d")
    clause = fr.accepted_clause(row, "review_changes_unhandled", "mml-m7-fsrlive20a-r1-review")
    assert clause is not None and fr.acceptance_hours(clause) == 12.0

    # 4b: lane_parked_minutes ACCEPTED for 6h must hold when one job finishes and the job list in the alert text changes
    key, subj = "lane_parked_minutes", "mml-m7-fin20pairs-r1"
    orig_text = "lane8: parked on jobs j10898, j10913 for 2h02m (limit 120m)"
    later_text = "lane8: parked on jobs j10913 for 2h17m (limit 120m)"
    store = fr.flowstore.FlowStore.open_rw(tmp_path / "flow.db")
    try:
        with store.transaction():
            store.stage_run(NOW, 6, "{}", {}, [(key, subj, orig_text)],
                            lambda _inf: ([(key, subj, orig_text)], {(key, subj): "new"}), 30)
            store.add_retro_row(NOW + M, "2026-12-30", "alert", None, "", "", "",
                                f"{key} {subj} ACCEPTED for 6h: waiting on long suite on coder8")
        in_force = {(key, subj): NOW}
        alerts = [(key, subj, later_text)]
        acc = fr.accepted_alerts(store, alerts, {}, NOW + 15 * M, 6)
        assert (key, subj) in acc and acc[(key, subj)][1] is True and acc[(key, subj)][2] == 6.0
        new, kinds = fr.new_alerts(alerts, in_force, NOW + 15 * M, 6, accepted=acc, accepted_hours=6)
        assert new == [] and kinds[(key, subj)] == "hold"
        # True alarm: after 6h expires, alert MUST repeat
        new_exp, kinds_exp = fr.new_alerts(alerts, in_force, NOW + 6 * H + 2 * M, 6, accepted=acc, accepted_hours=6)
        assert len(new_exp) == 1 and kinds_exp[(key, subj)] == "repeat"
    finally:
        store.close()


def test_flowfix20a_case6_review_changes_unhandled_fix_chain_and_ready_race(tmp_path):
    """Case 6: review_changes_unhandled must match NAMEfix2 for NAMEfix1, and survive a fix transitioning ready->running
    between servbot ls and servbot_runnable; failed/cancelled or earlier fix rounds must still alert."""
    # 6b: chained fix round mml-m7-fsrlive20afix2-r1 fixes mml-m7-fsrlive20afix1-r1
    assert fr._is_fix_id("mml-m7-fsrlive20afix2-r1", "mml-m7-fsrlive20afix1-r1")
    assert not fr._is_fix_id("mml-m7-fsrlive20afix1-r1", "mml-m7-fsrlive20afix1-r1")
    assert not fr._is_fix_id("mml-m7-fsrlive20afix1-r1", "mml-m7-fsrlive20afix2-r1")
    assert not fr._is_fix_id("mml-m7-otherfix2-r1", "mml-m7-fsrlive20afix1-r1")
    assert not fr._is_fix_id("mml-m7-fsrlive20afix0-r1", "mml-m7-fsrlive20afix1-r1")

    rev = {"id": "mml-m7-fsrlive20afix1-r1-review", "role": "review", "state": "done",
           "of": "mml-m7-fsrlive20afix1-r1", "seq": 10, "started": NOW - 40 * M, "finished": NOW - 30 * M,
           "note": "VERDICT: CHANGES REQUESTED", "report": "/tmp/m7-fsrlive20afix1-r1-review.md"}
    fix2 = {"id": "mml-m7-fsrlive20afix2-r1", "role": "code", "state": "running",
            "created": NOW - 25 * M, "deps": [], "brief": None}
    assert fr.unhandled_reviews([rev, fix2], [], NOW, 20, 24, runnable=set()) == []
    # True alarm: failed fix2 must still fire
    fix2_failed = dict(fix2, state="failed")
    assert len(fr.unhandled_reviews([rev, fix2_failed], [], NOW, 20, 24, runnable=set())) == 1

    # 6a: fix1 was 'ready' in tasks snapshot, transitioned to 'running' in servbot.db before servbot_runnable ran
    db_path = tmp_path / "servbot.db"
    con = sqlite3.connect(db_path)
    con.executescript(
        "CREATE TABLE tasks (id TEXT PRIMARY KEY, queue TEXT, role TEXT, state TEXT, deps TEXT, merged_deps TEXT, "
        "claims TEXT, ready_at REAL, created REAL, started REAL, finished REAL);"
        "CREATE TABLE prereview (task TEXT PRIMARY KEY, state TEXT, updated REAL);"
    )
    con.execute("INSERT INTO tasks VALUES (?,?,?,?,?,?,?,?,?,?,?)",
                ("mml-m7-fsrlive20afix1-r1", "mml", "code", "running", "[]", "[]", "[]",
                 NOW - 25 * M, NOW - 25 * M, NOW - 24 * M, None))
    con.execute("INSERT INTO tasks VALUES (?,?,?,?,?,?,?,?,?,?,?)",
                ("mml-m7-deadfix1-r1", "mml", "code", "failed", "[]", "[]", "[]",
                 NOW - 25 * M, NOW - 25 * M, NOW - 24 * M, NOW - 23 * M))
    con.commit()
    con.close()

    class _FakeCore:
        HOLDING = ("running", "parked", "ready")
        @staticmethod
        def holders(_db, _q): return []
        @staticmethod
        def blockers(_db, _t, _h): return []
        @staticmethod
        def claim_overlap(_a, _b): return False

    waiting = set()
    runnable = fr.servbot_runnable(db_path, "mml", tmp_path / "events.log", core=_FakeCore(), now=NOW, waiting=waiting)
    assert "mml-m7-fsrlive20afix1-r1" in (set(runnable) | waiting)
    assert "mml-m7-deadfix1-r1" not in (set(runnable) | waiting)


def test_flowfix20a_case7_tips_reads_open_cli_and_closed_db(tmp_path, monkeypatch):
    """Case 7: with servbot.db present, collect() calls `servbot tip ls` without `--all` (open tips only) and reads closed tips
    from servbot.db, with a bounded tips timeout <= 30s."""
    assert fr.SERVBOT_TIMEOUT_S["tips"] <= 30
    repo, orch = tmp_path / "repo", tmp_path / "orch"
    (repo / "config").mkdir(parents=True)
    (repo / "config" / "servbot.yaml").write_text("panes:\n  a: {lane: laneA, branch: brA}\n")
    orch.mkdir()
    db_path = tmp_path / "servbot.db"
    con = sqlite3.connect(db_path)
    con.executescript(
        "CREATE TABLE tips (id TEXT PRIMARY KEY, queue TEXT, lane TEXT, rev TEXT, title TEXT, tasks TEXT, fixes TEXT, "
        "job TEXT, state TEXT, note TEXT, merged_as TEXT, superseded_by TEXT, contained TEXT, created REAL, closed REAL);"
    )
    con.execute("INSERT INTO tips VALUES (?,?,?,?,?,?,?,?,?,?,?,?,?,?,?)",
                ("t1", "q", "laneA", "a" * 40, "done", '["c1"]', "[]", None, "merged", None, "b" * 40, None, "[]",
                 NOW - 2 * H, NOW - H))
    con.commit()
    con.close()
    monkeypatch.setenv("SERVBOT_DB", str(db_path))

    tip_cmds = []
    tasks = [
        {"id": "c1", "role": "code", "state": "done", "seq": 1, "created": NOW - 3 * H, "finished": NOW - 2 * H},
        {"id": "c1-rev", "role": "review", "state": "done", "of": "c1", "seq": 2, "created": NOW - 2 * H,
         "finished": NOW - 90 * M, "note": "VERDICT: APPROVE"},
    ]
    open_tips = [{"id": "t2", "lane": "laneA", "rev": "c" * 40, "state": "open", "status": "waiting",
                  "tasks": ["c2"], "fixes": [], "contained": [], "reviews": [], "contained_reviews": [],
                  "created": NOW - 10 * M, "closed": None}]

    def fake(cmd, cwd=None, **kw):
        if cmd[0] == "servbot" and cmd[1] == "tip":
            tip_cmds.append(list(cmd))
            return 0, json.dumps(open_tips), ""
        if cmd[0] == "servbot" and cmd[1] == "ls":
            return 0, json.dumps(tasks), ""
        if cmd[0] == "servbot" and cmd[1] == "job":
            return 0, "[]", ""
        if cmd[0] == "git" and "cat-file" in cmd:
            lines = [f"{s} missing" for s in (kw.get("input") or "").splitlines() if s]
            return 0, "\n".join(lines) + ("\n" if lines else ""), ""
        return 0, "", ""

    monkeypatch.setattr(fr, "_run", fake)
    d = fr.collect({"repo": str(repo), "orch_dir": str(orch), "queue": "q", "window_hours": 24}, NOW, {"branches": {}})
    assert tip_cmds and "--all" not in tip_cmds[0]
    by_tip = {t["id"]: t for t in d["tips"]}
    assert set(by_tip) == {"t1", "t2"}
    assert by_tip["t1"]["state"] == "merged" and by_tip["t1"]["reviews"] == [{"task": "c1", "review": "c1-rev"}]


def test_flowfix20a_case8_lane_parked_minutes_suppresses_running_mjs_inside_limit():
    """Case 8: lane_parked_minutes does not fire when the parked task waits on an MJS job RUNNING inside its own time limit;
    keeps the alarm when past its limit, unknown to MJS, queued longer than the limit, or MJS cannot be asked."""
    mid = "261230-193346-39d654"
    t = dict(coder_task("mml-m7-fin20card-r1", state="parked", lane="laneA"), started=NOW - 4 * H)
    j = {"id": "j10907", "task": t["id"], "state": "open", "created": NOW - 3 * H,
         "handle": {"cmd": ["python3", "mjswake.py", mid]}}
    base_d = data(tasks=[t], jobs=[j], parked_at={t["id"]: NOW - 3 * H})

    # Running inside its own 4h limit -> suppressed
    pm_ok = {"jobs": {mid: {"id": mid, "state": "running", "submitted": NOW - 3 * H, "started": NOW - 3 * H, "timeout": 4 * H}},
             "job_mjs_ids": {"j10907": [mid]}}
    _, a_ok = run(dict(base_d, parked_mjs=pm_ok))
    assert "lane_parked_minutes" not in keys(a_ok)

    # Past its own time limit (running 4h01m > 4h) -> ALARMS
    pm_past = {"jobs": {mid: {"id": mid, "state": "running", "submitted": NOW - 5 * H, "started": NOW - 4 * H - 60, "timeout": 4 * H}},
               "job_mjs_ids": {"j10907": [mid]}}
    _, a_past = run(dict(base_d, parked_mjs=pm_past))
    assert "lane_parked_minutes" in keys(a_past)

    # Unknown to MJS -> ALARMS
    pm_unk = {"jobs": {}, "job_mjs_ids": {"j10907": [mid]}}
    _, a_unk = run(dict(base_d, parked_mjs=pm_unk))
    assert "lane_parked_minutes" in keys(a_unk)

    # Queued longer than the limit (121m > 120m) -> ALARMS
    pm_q = {"jobs": {mid: {"id": mid, "state": "queued", "submitted": NOW - 121 * M, "started": None, "timeout": 4 * H}},
            "job_mjs_ids": {"j10907": [mid]}}
    _, a_q = run(dict(base_d, parked_mjs=pm_q))
    assert "lane_parked_minutes" in keys(a_q)

    # MJS cannot be asked -> ALARMS as today
    pm_err = {"error": "timed out", "jobs": None, "job_mjs_ids": {"j10907": [mid]}}
    _, a_err = run(dict(base_d, parked_mjs=pm_err))
    assert "lane_parked_minutes" in keys(a_err)


def test_flowfix20a_case4_accepted_label_and_until_changed_and_other_panes(tmp_path):
    """Case 4 contract & nearest-case tests: leading ACCEPTED for Nh label with pane aside; task_pane_idle and
    unprocessed_event text-list stability; ACCEPTED until changed still repeats when the underlying cause changes;
    multi-pane clause never borrows another pane's acceptance."""
    # Leading label with non-pane subject and pane in reason
    row = "ACCEPTED for 12h: review_changes_unhandled mml-m7-fsrlive20a-r1-review (coder1 busy)"
    clause = fr.accepted_clause(row, "review_changes_unhandled", "mml-m7-fsrlive20a-r1-review")
    assert clause is not None and fr.acceptance_hours(clause) == 12.0

    # Nearest refusals: pane appears BEFORE ACCEPTED, or pane appears inside the leading label before `:` -> must not match
    row_refused = "review_changes_unhandled mml-m7-fsrlive20a-r1-review: coder1 starved ACCEPTED for 12h"
    assert fr.accepted_clause(row_refused, "review_changes_unhandled", "mml-m7-fsrlive20a-r1-review") is None
    row_label_refused = "ACCEPTED for 12h coder1: review_changes_unhandled mml-m7-fsrlive20a-r1-review"
    assert fr.accepted_clause(row_label_refused, "review_changes_unhandled", "mml-m7-fsrlive20a-r1-review") is None

    # Stable alert_cause for task_pane_idle_minutes and unprocessed_event_minutes
    assert fr.alert_cause("task_pane_idle_minutes", "t1", "pane mml-coder2 (idle) idle for 35m (limit 30m)", {}) == \
        fr.alert_cause("task_pane_idle_minutes", "t1", "pane mml-coder2 (done) idle for 50m (limit 30m)", {})
    assert fr.alert_cause("task_pane_idle_minutes", "t1", "pane mml-coder2 (idle) idle for 35m (limit 30m)", {}) != \
        fr.alert_cause("task_pane_idle_minutes", "t1", "pane mml-coder3 (idle) idle for 35m (limit 30m)", {})
    assert fr.alert_cause("unprocessed_event_minutes", "t1", "finished 35m ago (limit 30m; 2 unprocessed)", {}) == \
        fr.alert_cause("unprocessed_event_minutes", "t1", "finished 50m ago (limit 30m; 5 unprocessed)", {})

    # ACCEPTED until changed on approved_unmerged_hours still repeats when the reviewed revision changes
    key, subj = "approved_unmerged_hours", "mml-m7-flickfix1-r1"
    orig_text = "1 approved tip(s) unmerged (4 commit(s)), oldest mml-m7-flickfix1-r1 (f57a022a2) approved 3d3h ago (limit 6h)"
    new_rev_text = "1 approved tip(s) unmerged (4 commit(s)), oldest mml-m7-flickfix1-r1 (aaaaaaaaa) approved 3d4h ago (limit 6h)"
    store = fr.flowstore.FlowStore.open_rw(tmp_path / "flow.db")
    try:
        with store.transaction():
            store.stage_run(NOW, 6, "{}", {}, [(key, subj, orig_text)],
                            lambda _inf: ([(key, subj, orig_text)], {(key, subj): "new"}), 30)
            store.add_retro_row(NOW + M, "2026-12-30", "alert", None, "", "", "",
                                f"{key} {subj} ACCEPTED until changed: checked")
        in_force = {(key, subj): NOW}
        acc_same = fr.accepted_alerts(store, [(key, subj, orig_text)], {}, NOW + 10 * H, 6)
        assert fr.new_alerts([(key, subj, orig_text)], in_force, NOW + 10 * H, 6, accepted=acc_same)[0] == []
        acc_diff = fr.accepted_alerts(store, [(key, subj, new_rev_text)], {}, NOW + 10 * H, 6)
        assert acc_diff[(key, subj)][1] is False
        new, kinds = fr.new_alerts([(key, subj, new_rev_text)], in_force, NOW + 10 * H, 6, accepted=acc_diff)
        assert len(new) == 1 and kinds[(key, subj)] == "repeat"
    finally:
        store.close()


def test_flowfix20a_case7_closed_tips_fail_closed_and_dedup(tmp_path, monkeypatch):
    """Case 7 contract tests: corrupt JSON, non-list task field, unknown state, duplicate id, unreadable DB, and
    open->merged transition deduplication."""
    def _mk_db(name, row_sql, params):
        p = tmp_path / name
        con = sqlite3.connect(p)
        con.executescript(
            "CREATE TABLE tips (id TEXT PRIMARY KEY, queue TEXT, lane TEXT, rev TEXT, title TEXT, tasks TEXT, fixes TEXT, "
            "job TEXT, state TEXT, note TEXT, merged_as TEXT, superseded_by TEXT, contained TEXT, created REAL, closed REAL);"
        )
        con.execute(row_sql, params)
        con.commit()
        con.close()
        return p

    ins = "INSERT INTO tips VALUES (?,?,?,?,?,?,?,?,?,?,?,?,?,?,?)"
    # Malformed JSON in tasks
    p_bad_json = _mk_db("bad_json.db", ins,
                        ("t1", "q", "laneA", "a" * 40, "", "{bad", "[]", None, "merged", None, None, None, "[]", NOW, NOW))
    with pytest.raises(fr.CollectError, match="malformed JSON"):
        fr.servbot_closed_tips(p_bad_json, "q", [])

    # Non-list tasks
    p_non_list = _mk_db("non_list.db", ins,
                        ("t1", "q", "laneA", "a" * 40, "", '"c1"', "[]", None, "merged", None, None, None, "[]", NOW, NOW))
    with pytest.raises(fr.CollectError, match="non-list"):
        fr.servbot_closed_tips(p_non_list, "q", [])

    # Unknown state
    p_bad_state = _mk_db("bad_state.db", ins,
                         ("t1", "q", "laneA", "a" * 40, "", "[]", "[]", None, "bogus", None, None, None, "[]", NOW, NOW))
    with pytest.raises(fr.CollectError, match="unknown state"):
        fr.servbot_closed_tips(p_bad_state, "q", [])

    # Unreadable / non-sqlite file -> collect() records unread["tips"] (fail closed)
    bad_db = tmp_path / "corrupt.db"
    bad_db.write_bytes(b"not a sqlite database")
    repo, orch = tmp_path / "repo", tmp_path / "orch"
    (repo / "config").mkdir(parents=True)
    (repo / "config" / "servbot.yaml").write_text("panes: {}\n")
    orch.mkdir()
    monkeypatch.setenv("SERVBOT_DB", str(bad_db))
    monkeypatch.setattr(fr, "_run", lambda cmd, cwd=None, **kw: (0, "[]" if cmd[0] == "servbot" else "", ""))
    d = fr.collect({"repo": str(repo), "orch_dir": str(orch), "queue": "q", "window_hours": 24}, NOW, {"branches": {}})
    assert "tips" in d["unread"] and d["tips"] == []

    # Open tip that closed in servbot.db between open query and DB read -> deduplicated, closed row wins
    p_dedup = _mk_db("dedup.db", ins,
                     ("t1", "q", "laneA", "a" * 40, "", "[]", "[]", None, "merged", None, "b" * 40, None, "[]", NOW - H, NOW))
    monkeypatch.setenv("SERVBOT_DB", str(p_dedup))
    open_row = [{"id": "t1", "lane": "laneA", "rev": "a" * 40, "state": "open", "status": "ready",
                 "tasks": [], "fixes": [], "contained": [], "reviews": [], "contained_reviews": [], "created": NOW - H}]
    monkeypatch.setattr(fr, "_run", lambda cmd, cwd=None, **kw: (
        0, json.dumps(open_row) if cmd[0] == "servbot" and cmd[1] == "tip" else ("[]" if cmd[0] == "servbot" else ""), ""))
    d2 = fr.collect({"repo": str(repo), "orch_dir": str(orch), "queue": "q", "window_hours": 24}, NOW, {"branches": {}})
    assert "tips" not in d2["unread"]
    assert len(d2["tips"]) == 1 and d2["tips"][0]["state"] == "merged"


def test_flowfix20a_case8_proc_pid_start_and_mjs_contract_matrix(tmp_path, monkeypatch):
    """Case 8 contract tests (rows (a)-(f)): /proc cmdline + pid_start verification, PID reuse refusal,
    parse_mjs_active_jobs closed state list, collect_parked_mjs exit/timeout/parse failures, multi-job boundaries."""
    mid1 = "261230-193346-39d654"
    mid2 = "261230-193405-4d5222"
    proc = tmp_path / "proc"
    pdir = proc / "4242"
    pdir.mkdir(parents=True)
    # 20 fields after ')': index 19 (0-based) is starttime = 18246731
    stat_fields = ["S"] + ["0"] * 18 + ["18246731", "0"]
    (pdir / "stat").write_text(f"4242 (python3 (wait)) {' '.join(stat_fields)}\n")
    (pdir / "cmdline").write_bytes(
        b"python3\x00/home/chris/mjswake.py\x00" + mid1.encode() + b"\x00" + mid2.encode() + b"\x00" + mid1.encode() + b"\x00"
    )

    # Exact pid_start match -> extracts deduplicated MJS IDs
    j_ok = {"id": "j1", "handle": {"pid": 4242, "pid_start": 18246731, "cmd": ["python3", "..."]}}
    assert fr.job_mjs_ids(j_ok, proc_root=proc) == [mid1, mid2]
    # PID reuse (pid_start mismatch) -> fails closed ([])
    j_reuse = {"id": "j1", "handle": {"pid": 4242, "pid_start": 99999999, "cmd": ["python3", mid1]}}
    assert fr.job_mjs_ids(j_reuse, proc_root=proc) == []
    # Unreadable /proc/<pid> -> fails closed ([])
    j_gone = {"id": "j1", "handle": {"pid": 9999, "pid_start": 1, "cmd": ["python3", mid1]}}
    assert fr.job_mjs_ids(j_gone, proc_root=proc) == []
    # Non-MJS waiter -> []
    (pdir / "cmdline").write_bytes(b"/home/chris/.cache/mml-tmp/orchfix/waitunlock.sh\x00")
    assert fr.job_mjs_ids(j_ok, proc_root=proc) == []

    # parse_mjs_active_jobs: closed state list, duplicate id, malformed JSON
    valid_json = json.dumps([
        {"id": mid1, "state": "running", "submitted": NOW - H, "started": NOW - 50 * M, "timeout": 4 * H},
        {"id": mid2, "state": "queued", "submitted": NOW - 10 * M, "started": None, "timeout": 2 * H},
    ])
    parsed = fr.parse_mjs_active_jobs(valid_json)
    assert parsed is not None and set(parsed) == {mid1, mid2}
    assert fr.parse_mjs_active_jobs("") is None
    assert fr.parse_mjs_active_jobs("{bad") is None
    assert fr.parse_mjs_active_jobs(json.dumps([{"id": mid1, "state": "paused"}])) is None
    assert fr.parse_mjs_active_jobs(json.dumps([{"id": mid1, "state": "running"}, {"id": mid1, "state": "running"}])) is None

    # collect_parked_mjs: non-zero exit, timeout, unparseable output -> error set (alarms stay on)
    parked_task = coder_task("t1", state="parked", lane="laneA")
    open_job = {"id": "j1", "task": "t1", "state": "open", "created": NOW - 3 * H, "handle": {"cmd": ["mjswake.py", mid1]}}
    assert fr.collect_parked_mjs([], [parked_task]) is None
    monkeypatch.setattr(fr, "_run", lambda cmd, **kw: (2, "", "daemon down"))
    res_rc = fr.collect_parked_mjs([open_job], [parked_task])
    assert res_rc["jobs"] is None and res_rc["error"] == "exit 2"
    monkeypatch.setattr(fr, "_run", lambda cmd, **kw: (_ for _ in ()).throw(fr.CollectError("mjs ls timed out after 2s")))
    res_to = fr.collect_parked_mjs([open_job], [parked_task])
    assert res_to["jobs"] is None and res_to["error"] == "timed out"
    monkeypatch.setattr(fr, "_run", lambda cmd, **kw: (0, "not-json", ""))
    res_bad = fr.collect_parked_mjs([open_job], [parked_task])
    assert res_bad["jobs"] is None and res_bad["error"] == "unparseable output"

    # Multi-job and boundary checks in parked_task_mjs_healthy
    w = [open_job]
    # Running inside limit + second job queued <= 120m -> suppressed
    pm_mix_ok = {
        "jobs": {
            mid1: {"id": mid1, "state": "running", "submitted": NOW - 3 * H, "started": NOW - 3 * H, "timeout": 4 * H},
            mid2: {"id": mid2, "state": "queued", "submitted": NOW - 30 * M, "started": None, "timeout": 2 * H},
        },
        "job_mjs_ids": {"j1": [mid1, mid2]},
    }
    assert fr.parked_task_mjs_healthy(w, pm_mix_ok, NOW, 120 * M) is True
    # Running inside limit + second job queued > 120m -> ALARMS
    pm_mix_q = dict(pm_mix_ok, jobs={
        mid1: pm_mix_ok["jobs"][mid1],
        mid2: {"id": mid2, "state": "queued", "submitted": NOW - 121 * M, "started": None, "timeout": 2 * H},
    })
    assert fr.parked_task_mjs_healthy(w, pm_mix_q, NOW, 120 * M) is False
    # Only queued <= 120m (nothing running yet) -> ALARMS
    pm_only_q = {"jobs": {mid2: {"id": mid2, "state": "queued", "submitted": NOW - 30 * M, "started": None, "timeout": 2 * H}},
                 "job_mjs_ids": {"j1": [mid2]}}
    assert fr.parked_task_mjs_healthy(w, pm_only_q, NOW, 120 * M) is False
    # Terminal state (done/failed/cancelled/lost) while Servbot job still open -> ALARMS
    for term in ("done", "failed", "cancelled", "lost"):
        pm_term = {"jobs": {mid1: {"id": mid1, "state": term, "submitted": NOW - 3 * H, "started": NOW - 3 * H, "timeout": 4 * H}},
                   "job_mjs_ids": {"j1": [mid1]}}
        assert fr.parked_task_mjs_healthy(w, pm_term, NOW, 120 * M) is False
    # Missing/invalid started or timeout -> ALARMS
    pm_bad_lim = {"jobs": {mid1: {"id": mid1, "state": "running", "submitted": NOW - 3 * H, "started": NOW - 3 * H, "timeout": 0}},
                  "job_mjs_ids": {"j1": [mid1]}}
    assert fr.parked_task_mjs_healthy(w, pm_bad_lim, NOW, 120 * M) is False
    # Two Servbot open jobs: one has healthy MJS job, second has no MJS IDs -> ALARMS
    w2 = [open_job, {"id": "j2", "task": "t1", "state": "open", "created": NOW - 3 * H, "handle": {"cmd": ["waitunlock.sh"]}}]
    pm_partial = {"jobs": {mid1: pm_mix_ok["jobs"][mid1]}, "job_mjs_ids": {"j1": [mid1], "j2": []}}
    assert fr.parked_task_mjs_healthy(w2, pm_partial, NOW, 120 * M) is False


def test_flowfix20a_real_shape_dry_run_before_and_after(tmp_path, monkeypatch, capsys):
    """Real-shape end-to-end --dry-run through main() reproducing the 12-30 false alarms (parked running MJS job,
    chained fix2, ready->running fix1) alongside one real alarm that MUST still fire."""
    repo, orch = tmp_path / "repo", tmp_path / "orch"
    (repo / "config").mkdir(parents=True)
    (repo / "config" / "servbot.yaml").write_text("panes:\n  mml-coder: {lane: lane1, branch: farmhits}\n")
    orch.mkdir()
    mid_ok = "261230-193346-39d654"
    mid_past = "261230-174511-482ef7"
    tasks = [
        dict(coder_task("mml-m7-fin20card-r1", state="parked", lane="lane1"), started=NOW - 4 * H),
        dict(coder_task("mml-m7-stuck-r1", state="parked", lane="lane1"), started=NOW - 5 * H),
        {"id": "mml-m7-fsrlive20afix1-r1-review", "role": "review", "state": "done", "of": "mml-m7-fsrlive20afix1-r1",
         "seq": 10, "started": NOW - 40 * M, "finished": NOW - 30 * M,
         "note": "VERDICT: CHANGES REQUESTED", "report": str(tmp_path / "r1.md")},
        {"id": "mml-m7-fsrlive20afix2-r1", "role": "code", "state": "running", "created": NOW - 25 * M, "deps": [], "brief": None},
    ]
    jobs = [
        {"id": "j10907", "task": "mml-m7-fin20card-r1", "state": "open", "created": NOW - 3 * H,
         "handle": {"cmd": ["python3", "mjswake.py", mid_ok]}},
        {"id": "j10889", "task": "mml-m7-stuck-r1", "state": "open", "created": NOW - 5 * H,
         "handle": {"cmd": ["python3", "mjswake.py", mid_past]}},
    ]
    mjs_active = [
        {"id": mid_ok, "state": "running", "submitted": NOW - 3 * H, "started": NOW - 3 * H, "timeout": 4 * H},
        {"id": mid_past, "state": "running", "submitted": NOW - 5 * H, "started": NOW - 4 * H - 60, "timeout": 4 * H},
    ]

    def fake(cmd, cwd=None, **kw):
        if cmd[0] == "servbot":
            if cmd[1] == "ls": return 0, json.dumps(tasks), ""
            if cmd[1] == "job": return 0, json.dumps(jobs), ""
            return 0, "[]", ""
        if cmd[0] == "mjs" and cmd[1] == "ls" and "--since" not in cmd:
            return 0, json.dumps(mjs_active), ""
        if cmd[0] == "mjs" and cmd[1] == "ls":
            return 0, "[]", ""
        if cmd[0] == "mjs" and cmd[1] == "hosts":
            return 0, REAL_MJS_HOSTS, ""
        return 0, "", ""

    monkeypatch.setattr(fr, "_run", fake)
    monkeypatch.setenv("SERVBOT_DB", str(tmp_path / "missing.db"))
    rc = fr.main(["--dry-run", "--repo", str(repo), "--orch-dir", str(orch), "--queue", "mml", "--now", str(NOW)])
    out = capsys.readouterr().out
    assert rc == 1
    assert "ALERT lane_parked_minutes mml-m7-stuck-r1:" in out
    assert "ALERT lane_parked_minutes mml-m7-fin20card-r1:" not in out
    assert "ALERT review_changes_unhandled mml-m7-fsrlive20afix1-r1-review:" not in out


def test_flowfix20a_case5_prereview_hold_and_invalid_queue_config(sbq):
    """Case 5: with real Servbot source, a same-lane stacked follow-up clears code_dependency_hold once prereview passes
    while an unbound follow-up stays held (repaired in 6de1d15b4c); an unreadable queue config fails closed and holds both."""
    sbq.add("work", state="done", finished=NOW - 3 * H, lane="decomp")
    sbq.add("next", deps=["work"], created=NOW - 4 * H, lane="decomp")
    sbq.add("unbound", deps=["work"], created=NOW - 4 * H)
    sbq.db.execute("INSERT INTO prereview (task, state, updated) VALUES ('work', 'passed', ?)", (NOW - 7 * M,))
    # Valid queue config: same-lane stacked follow-up clears code_dependency_hold; unbound stays held.
    assert sbq.runnable() == {"next": NOW - 7 * M}
    # Planted fault: missing queue config fails load_config so Servbot fails closed and holds 'next' too.
    sbq.db.execute("UPDATE queues SET config='/nonexistent/flowfix20a-missing-queue.yaml' WHERE name='mml'")
    assert sbq.runnable() == {}
    assert sbq.report()[:3] == ([], [], False)


@pytest.mark.parametrize("case,alarm", [
    ("review", False), ("mixed", False), ("mixed-reversed", False), ("duplicate-token", False),
    ("queued", False), ("starting", False), ("done", False), ("second-map", False),
    ("overdue", True), ("bad-timeout", True), ("missing-start", True), ("future-start", True),
    ("old-queued", True), ("old-starting", True), ("missing-submit", True),
    ("failed", True), ("lost", True), ("cancelled", True), ("unknown-state", True),
    ("unknown-group", True), ("no-active", True), ("queued-only", True), ("second-map-idle", True),
    ("unknown-job", True), ("missing-child", True), ("duplicate-child", True), ("missing-id", True),
    ("missing-group", True), ("wrong-group", True), ("bad-group", True), ("bad-state", True),
    ("group-exit", True), ("group-timeout", True), ("group-truncated", True), ("active-exit", True),
])
def test_map_waiter(case, alarm, tmp_path, monkeypatch, capsys):
    """Exercise the report entry point. Only the group listing sees finished siblings."""
    repo, orch = tmp_path / "repo", tmp_path / "orch"
    (repo / "config").mkdir(parents=True)
    (repo / "config" / "servbot.yaml").write_text("panes:\n  mml-coder: {lane: lane1, branch: farmhits}\n")
    orch.mkdir()
    task = dict(coder_task("mml-m7-fin20card-r1", state="parked", lane="lane1"), started=NOW - 4 * H)
    group, other = "g261230-193346-39d654", "g261230-193346-39d655"
    runner = dict(id="261230-193347-abcdef", group=group, state="running",
                  submitted=NOW - 4 * H, started=NOW - 3 * H, timeout=3 * H)
    sibling = dict(runner, id="261230-193348-abcdef")
    # A job with the same numeric suffix must never resolve the group.
    direct = dict(runner, id=group[1:], group=None)
    ids = [group]
    active, members = [runner], [runner]
    maps = {group: members}
    if case in ("mixed", "mixed-reversed", "unknown-group", "no-active", "queued-only", "unknown-job"):
        ids.append(direct["id"])
        if case != "unknown-job":
            active.append(direct)
        if case == "mixed-reversed":
            ids.reverse()
    if case == "duplicate-token":
        ids.append(group)
    if case == "unknown-group":
        active.remove(runner)
        members.clear()
    elif case == "no-active":
        active.remove(runner)
        runner["state"] = "done"
    elif case == "queued-only":
        runner.update(state="queued", submitted=NOW - M)
    elif case.startswith("second-map"):
        ids.append(other)
        sibling.update(group=other)
        if case == "second-map-idle":
            sibling.update(state="starting", submitted=NOW - M)
        maps[other] = [sibling]
        active.append(sibling)
    elif case in ("failed", "lost", "cancelled", "done"):
        members.append(dict(sibling, state=case))
    elif case in ("queued", "starting", "old-queued", "old-starting", "missing-submit"):
        sibling.update(state=case.split("-")[-1] if case != "missing-submit" else "queued",
                       submitted=NOW - 2 * H - int(case.startswith("old-")))
        if case == "missing-submit":
            del sibling["submitted"]
        active.append(sibling)
        members.insert(0, sibling)
    elif case in ("overdue", "bad-timeout", "missing-start", "future-start"):
        if case == "overdue":
            sibling["timeout"] -= 1
        elif case == "bad-timeout":
            sibling["timeout"] = 0
        elif case == "missing-start":
            del sibling["started"]
        else:
            sibling["started"] = NOW + 1
        active.append(sibling)
        members.append(sibling)
    elif case == "missing-child":
        active.append(sibling)
    elif case == "duplicate-child":
        members.append(runner)
    elif case in ("missing-id", "missing-group", "wrong-group", "bad-group", "unknown-state", "bad-state"):
        if case.startswith("missing-"):
            del sibling[case[8:]]
        else:
            sibling.update({"wrong-group": {"group": other}, "bad-group": {"group": []},
                            "unknown-state": {"state": "paused"}, "bad-state": {"state": {}}}[case])
        members.append(sibling)
    job = dict(id="j10907", task=task["id"], state="open", created=NOW - 3 * H,
               handle={"cmd": ["python3", "mjswake.py", *ids]})
    calls = []

    def fake(cmd, cwd=None, **kw):
        if cmd[0] == "git":
            return 0, "", ""
        if cmd[0] == "servbot":
            return 0, json.dumps({"ls": [task], "job": [job]}.get(cmd[1], [])), ""
        if cmd == ["mjs", "ls", "--json"]:
            return (2 if case == "active-exit" else 0), json.dumps(active), ""
        if cmd[:3] == ["mjs", "ls", "--group"]:
            assert cmd[4:] == ["--json"]
            calls.append(cmd[3])
            if case == "group-timeout":
                raise subprocess.TimeoutExpired(cmd, 2)
            if case == "group-truncated":
                return 0, '[{"id":', ""
            return (2 if case == "group-exit" else 0), json.dumps(maps[cmd[3]]), ""
        return 0, REAL_MJS_HOSTS if cmd[:2] == ["mjs", "hosts"] else "[]", ""

    monkeypatch.setattr(fr, "_run", fake)
    monkeypatch.setenv("SERVBOT_DB", str(tmp_path / "missing.db"))
    rc = fr.main(["--dry-run", "--repo", str(repo), "--orch-dir", str(orch), "--queue", "mml", "--now", str(NOW)])
    captured = capsys.readouterr()
    assert rc != 2, captured.err
    out = captured.out
    assert ("ALERT lane_parked_minutes mml-m7-fin20card-r1:" in out) == alarm, out
    assert rc == int(alarm)
    assert sorted(calls) == ([] if case == "active-exit" else sorted(maps))


# ---- m7-flowbound20a: ready/queued tasks bound to a busy lane while another same-model coder is free ----------------------------

def test_flowbound20a_starved_names_ready_and_queued_tasks_bound_to_busy_lane(tmp_path, monkeypatch, capsys):
    """01-01 21:44 case through fr.main() with a built servbot.db and flow.db (never skipped in MJS): two ready tasks
    (parked jobs finished) and a queued --lane task bound to busy lane1 must be named with their busy lane and
    ready-since time on free mml-coder2, while a free lane's tasks are not named."""
    db_path = tmp_path / "servbot.db"
    monkeypatch.setenv("SERVBOT_DB", str(db_path))
    repo, orch = tmp_path / "repo", tmp_path / "orch"
    (repo / "config").mkdir(parents=True)
    (repo / "config" / "servbot.yaml").write_text(
        "models:\n  opus: {agent: claude}\n  astra: {agent: codex}\n"
        "panes:\n"
        "  mml-coder: {model: opus, lane: lane1, worktree: /w/MML1-lane1, sections: [Coder rules]}\n"
        "  mml-coder2: {model: opus, lane: lane2, worktree: /w/MML1-lane2, sections: [Coder rules]}\n"
        "  mml-coder3: {model: astra, lane: lane3, worktree: /w/MML1-lane3, sections: [Coder rules]}\n"
    )
    orch.mkdir()

    tasks = [
        # lane1 is busy running a third task (unbound task dispatched to lane1: lane=None, run_lane=lane1, pane=mml-coder).
        {"seq": 1, "id": "mml-m7-busy-r1", "role": "code", "state": "running", "model": "opus", "lane": None,
         "run_lane": "lane1", "pane": "mml-coder", "deps": [], "claims": [], "created": NOW - 2 * H,
         "started": NOW - H, "finished": None, "ready_at": None},
        # Two ready tasks (parked tasks whose jobs finished) bound to lane1, plus a queued --lane lane1 task.
        {"seq": 2, "id": "mml-m7-parked1-r1", "role": "code", "state": "ready", "model": "opus", "lane": "lane1",
         "run_lane": "lane1", "pane": None, "deps": [], "claims": [], "created": NOW - 2 * H,
         "started": NOW - 90 * M, "finished": None, "ready_at": NOW - 35 * M},
        {"seq": 3, "id": "mml-m7-parked2-r1", "role": "code", "state": "ready", "model": "opus", "lane": "lane1",
         "run_lane": "lane1", "pane": None, "deps": [], "claims": [], "created": NOW - 2 * H,
         "started": NOW - 80 * M, "finished": None, "ready_at": NOW - 25 * M},
        {"seq": 4, "id": "mml-m7-queued1-r1", "role": "code", "state": "queued", "model": "opus", "lane": "lane1",
         "run_lane": None, "pane": None, "deps": [], "claims": [], "created": NOW - 15 * M,
         "started": None, "finished": None, "ready_at": None},
        # Controls that must NOT be named on opus mml-coder2:
        # - a blocked task bound to lane1 (unfinished dependency)
        {"seq": 5, "id": "mml-m7-blocked1-r1", "role": "code", "state": "queued", "model": "opus", "lane": "lane1",
         "run_lane": None, "pane": None, "deps": ["mml-m7-busy-r1"], "claims": [], "created": NOW - 40 * M,
         "started": None, "finished": None, "ready_at": None},
        # - an astra task bound to busy lane3 (different model)
        {"seq": 6, "id": "mml-m7-busy3-r1", "role": "code", "state": "running", "model": "astra", "lane": "lane3",
         "run_lane": "lane3", "pane": "mml-coder3", "deps": [], "claims": [], "created": NOW - H,
         "started": NOW - 30 * M, "finished": None, "ready_at": None},
        {"seq": 7, "id": "mml-m7-other-model-r1", "role": "code", "state": "ready", "model": "astra", "lane": "lane3",
         "run_lane": "lane3", "pane": None, "deps": [], "claims": [], "created": NOW - H,
         "started": NOW - 45 * M, "finished": None, "ready_at": NOW - 20 * M},
        # mml-coder2 finished its last task 30m ago and is free/dispatchable.
        {"seq": 8, "id": "mml-m7-prev2-r1", "role": "code", "state": "done", "model": "opus", "lane": "lane2",
         "run_lane": "lane2", "pane": "mml-coder2", "deps": [], "claims": [], "created": NOW - 2 * H,
         "started": NOW - 90 * M, "finished": NOW - 30 * M, "ready_at": None},
    ]

    def write_servbot_db(rows):
        if db_path.exists():
            db_path.unlink()
        con = sqlite3.connect(db_path)
        con.executescript(
            "CREATE TABLE tasks (id TEXT PRIMARY KEY, queue TEXT, role TEXT, state TEXT, deps TEXT, merged_deps TEXT, "
            "claims TEXT, ready_at REAL, created REAL, started REAL, finished REAL);"
            "CREATE TABLE prereview (task TEXT PRIMARY KEY, state TEXT, updated REAL);"
        )
        for t in rows:
            con.execute(
                "INSERT INTO tasks VALUES (?,?,?,?,?,?,?,?,?,?,?)",
                (t["id"], "mml", t["role"], t["state"], json.dumps(t["deps"]), "[]", json.dumps(t["claims"]),
                 t["ready_at"], t["created"], t["started"], t["finished"]),
            )
        con.commit()
        con.close()

    class _FakeCore:
        HOLDING = ("running", "parked", "ready")

        @staticmethod
        def holders(_db, _q):
            return []

        @staticmethod
        def blockers(db, t, _h):
            why = []
            for dep in json.loads(t["deps"] or "[]"):
                row = db.execute("SELECT state FROM tasks WHERE id=?", (dep,)).fetchone()
                if row is None or row["state"] != "done":
                    why.append(f"dependency {dep} is {row['state'] if row else 'missing'}")
            return why

        @staticmethod
        def claim_overlap(_a, _b):
            return False

    write_servbot_db(tasks)
    if fr.servbot_core() is None:
        real_runnable = fr.servbot_runnable
        monkeypatch.setattr(
            fr, "servbot_runnable",
            lambda *args, **kw: real_runnable(*args, **{**kw, "core": kw.get("core") or _FakeCore()}),
        )

    agents = [
        {"pane_id": "w1:p1", "terminal_id": "t1", "agent": "claude", "name": "mml-coder",
         "terminal_title_stripped": "mml-coder", "cwd": "/w/MML1-lane1", "agent_status": "working", "interactive_ready": False},
        {"pane_id": "w1:p2", "terminal_id": "t2", "agent": "claude", "name": "mml-coder2",
         "terminal_title_stripped": "mml-coder2", "cwd": "/w/MML1-lane2", "agent_status": "idle", "interactive_ready": True},
        {"pane_id": "w1:p3", "terminal_id": "t3", "agent": "codex", "name": "mml-coder3",
         "terminal_title_stripped": "mml-coder3", "cwd": "/w/MML1-lane3", "agent_status": "working", "interactive_ready": False},
    ]

    def fake(cmd, cwd=None, **kw):
        if cmd[0] == "git":
            return 0, "", ""
        if cmd[:2] == ["herdr", "agent"]:
            return 0, json.dumps({"result": {"agents": agents}}), ""
        if cmd[0] == "servbot":
            if cmd[1] == "ls":
                return 0, json.dumps(tasks), ""
            return 0, "[]", ""
        return 0, REAL_MJS_HOSTS if cmd[:2] == ["mjs", "hosts"] else "[]", ""

    monkeypatch.setattr(fr, "_run", fake)
    rc = fr.main(["--repo", str(repo), "--orch-dir", str(orch), "--queue", "mml", "--now", str(NOW)])
    cap = capsys.readouterr()
    out = cap.out
    assert rc == 1, cap.err
    assert "ALERT coder_starved_minutes mml-coder2:" in out
    assert "ready task(s) bound to busy lane:" in out
    for tid, st, ts in (
        ("mml-m7-parked1-r1", "ready", NOW - 35 * M),
        ("mml-m7-parked2-r1", "ready", NOW - 25 * M),
        ("mml-m7-queued1-r1", "queued", NOW - 15 * M),
    ):
        expected_part = f"{tid} ({st}, lane lane1, ready since {fr.when(ts, NOW)})"
        assert expected_part in out, out
        assert expected_part in (orch / "flow-report.md").read_text()
    assert "mml-m7-blocked1-r1" not in out
    assert "mml-m7-other-model-r1" not in out

    # Planted fault: lane1 becomes FREE (its running task finishes). Its tasks must NOT be named as bound to a busy lane
    # on mml-coder2; instead mml-coder itself is now a free coder with those ready tasks.
    tasks[0] = dict(tasks[0], state="done", finished=NOW - M)
    write_servbot_db(tasks)
    rc2 = fr.main(["--dry-run", "--repo", str(repo), "--orch-dir", str(orch), "--queue", "mml", "--now", str(NOW + M)])
    out2 = capsys.readouterr().out
    assert rc2 != 2
    assert "ready task(s) bound to busy lane:" not in out2
    starved_lines = [line for line in out2.splitlines() if "mml-coder2" in line]
    assert starved_lines
    for line in starved_lines:
        assert "mml-m7-parked1-r1" not in line, line
        assert "mml-m7-parked2-r1" not in line, line
        assert "mml-m7-queued1-r1" not in line, line
        assert "mml-m7-blocked1-r1" not in line, line
    assert "free coder mml-coder (opus): 4 ready task(s), first mml-m7-parked1-r1" in out2


@pytest.mark.parametrize("legacy_strip", [("bound_waiting",), ("task", "reason", "bound_waiting")])
def test_flowbound20a_old_disposition_keeps_muting(env, legacy_strip):
    """A disposition written before flowbound20a (stored figures without bound_waiting, or pre-alertquiet1) must keep
    muting coder_starved_minutes even when bound-waiting tasks are present, while a new cause still wakes."""
    coders = [
        {"pane": "mml-coder", "model": "opus", "lane": "lane1", "kind": "claude", "worktrees": ["/w/MML1-lane1"]},
        {"pane": "mml-coder2", "model": "opus", "lane": "lane2", "kind": "claude", "worktrees": ["/w/MML1-lane2"]},
    ]
    busy = dict(task("busy1", lane="lane1", state="running", started=NOW - H), model="opus", pane="mml-coder")
    bound1 = dict(task("bound1", lane="lane1", state="ready"), model="opus", created=NOW - 2 * H, ready_at=NOW - 30 * M)
    prev2 = done_on("mml-coder2", NOW - H, id="prev2")
    env["state"]["data"] = data(coders=coders, tasks=[busy, bound1, prev2],
                                agent_states={"mml-coder": agent_rec(coders[0], status="working", ready=False),
                                              "mml-coder2": agent_rec(coders[1])})
    assert fr.main(at(env, NOW)) == 1
    # Simulate an older flow.db run recorded before this change.
    with sqlite3.connect(env["orch"] / "flow.db") as con:
        row = con.execute("SELECT id, figures FROM runs ORDER BY id DESC LIMIT 1").fetchone()
        figures = json.loads(row[1])
        for c in figures["starved_coders"]:
            for k in legacy_strip:
                c.pop(k, None)
        con.execute("UPDATE runs SET figures=? WHERE id=?", (json.dumps(figures), row[0]))
    add_acceptance(env, NOW + M, "coder2 starved ACCEPTED")
    # Still muted at NOW + 121m despite bound1 waiting on busy lane1.
    assert fr.main(at(env, NOW + 121 * M)) == 0
    # Planted fault: mml-coder2 runs and finishes a new task -> new cause must wake.
    env["state"]["data"]["tasks"][2] = done_on("mml-coder2", NOW + 100 * M, id="prev2-new")
    assert fr.main(at(env, NOW + 122 * M)) == 1


def test_flowbound20a_new_disposition_mutes_same_bound_set_and_wakes_on_new_bound_task(env):
    """A disposition written after flowbound20a stays muted while the same bound tasks wait (age ticks only),
    and wakes if a new ready task becomes bound to a busy lane."""
    coders = [
        {"pane": "mml-coder", "model": "opus", "lane": "lane1", "kind": "claude", "worktrees": ["/w/MML1-lane1"]},
        {"pane": "mml-coder2", "model": "opus", "lane": "lane2", "kind": "claude", "worktrees": ["/w/MML1-lane2"]},
    ]
    busy = dict(task("busy1", lane="lane1", state="running", started=NOW - H), model="opus", pane="mml-coder")
    bound1 = dict(task("bound1", lane="lane1", state="ready"), model="opus", created=NOW - 2 * H, ready_at=NOW - 30 * M)
    prev2 = done_on("mml-coder2", NOW - H, id="prev2")
    env["state"]["data"] = data(coders=coders, tasks=[busy, bound1, prev2],
                                agent_states={"mml-coder": agent_rec(coders[0], status="working", ready=False),
                                              "mml-coder2": agent_rec(coders[1])})
    assert fr.main(at(env, NOW)) == 1
    add_acceptance(env, NOW + M, "coder2 starved ACCEPTED")
    # Same bound set, only elapsed time changed -> stays muted.
    assert fr.main(at(env, NOW + 121 * M)) == 0
    # A second ready task appears on busy lane1 -> cause changed -> wakes.
    bound2 = dict(task("bound2", lane="lane1", state="ready"), model="opus", created=NOW - H, ready_at=NOW + 100 * M)
    env["state"]["data"]["tasks"].append(bound2)
    assert fr.main(at(env, NOW + 122 * M)) == 1


@pytest.mark.parametrize("state,expected", [
    ("ready", True), ("queued", True),
    ("running", False), ("parked", False), ("done", False), ("failed", False), ("cancelled", False),
    ("unknown", False), (None, False), ("", False),
])
def test_flowbound20a_bound_waiting_closed_states_and_identity(state, expected):
    """Contract (a)/(f): only queued/ready code tasks matching the free coder's model on a busy other lane are named."""
    coders = [
        {"pane": "mml-coder", "model": "opus", "lane": "lane1", "kind": "claude", "worktrees": ["/w/MML1-lane1"]},
        {"pane": "mml-coder2", "model": "opus", "lane": None, "kind": "claude", "worktrees": None},
    ]
    busy = dict(task("busy1", lane=None, state="running", started=NOW - H), model="opus", pane="mml-coder")
    cand = dict(task("cand1", lane="lane1", state=state), model="opus", created=NOW - 30 * M, ready_at=NOW - 20 * M)
    prev2 = done_on("mml-coder2", NOW - H, id="prev2")
    d = data(coders=coders, tasks=[busy, cand, prev2],
             agent_states={"mml-coder": agent_rec(coders[0], status="working", ready=False),
                           "mml-coder2": agent_rec(coders[1], cwd="/w/any")})
    f, alerts = run(d)
    starved = [c for c in f["starved_coders"] if c["pane"] == "mml-coder2"]
    assert len(starved) == 1
    ids = [b["id"] for b in starved[0]["bound_waiting"]]
    assert ids == (["cand1"] if expected else [])
    alert_text = next(t for k, s, t in alerts if k == "coder_starved_minutes" and s == "mml-coder2")
    assert ("cand1" in alert_text) == expected
    # Non-code role never counts even in ready state.
    if expected:
        cand_rev = dict(cand, role="review")
        f2, _ = run(data(coders=coders, tasks=[busy, cand_rev, prev2],
                         agent_states={"mml-coder": agent_rec(coders[0], status="working", ready=False),
                                       "mml-coder2": agent_rec(coders[1], cwd="/w/any")}))
        assert f2["starved_coders"][0]["bound_waiting"] == []


@pytest.mark.parametrize("tip_state,live", [(None, False), ("dropped", False), ("superseded", False), ("open", True)])
def test_flowbound20a_live_followup_dropped_or_missing_tip(tmp_path, tip_state, live):
    """Point 3 (never skipped in MJS): _live_followup uses blockers() and open tips so a fix waiting on a done task
    whose tip was dropped, superseded, or never landed does not clear review_changes_unhandled."""
    db_path = tmp_path / "servbot.db"
    con = sqlite3.connect(db_path)
    con.row_factory = sqlite3.Row
    con.executescript(
        "CREATE TABLE tasks (id TEXT PRIMARY KEY, queue TEXT, role TEXT, state TEXT, deps TEXT, merged_deps TEXT, "
        "claims TEXT, ready_at REAL, created REAL, started REAL, finished REAL);"
        "CREATE TABLE prereview (task TEXT PRIMARY KEY, state TEXT, updated REAL);"
        "CREATE TABLE tips (id TEXT PRIMARY KEY, queue TEXT, state TEXT, tasks TEXT, fixes TEXT, contained TEXT);"
    )
    con.execute("INSERT INTO tasks VALUES ('dep','mml','code','done','[]','[]','[]',NULL,?,?,?)", (NOW - 2 * H, NOW - 2 * H, NOW - H))
    con.execute("INSERT INTO tasks VALUES ('codefix1-r1','mml','code','queued','[\"dep\"]','[]','[]',NULL,?,NULL,NULL)", (NOW - M,))
    if tip_state is not None:
        con.execute("INSERT INTO tips VALUES ('t1','mml',?,'[\"dep\"]','[]','[]')", (tip_state,))
    con.commit()
    con.close()

    class _FakeCore:
        HOLDING = ("running", "parked", "ready")

        @staticmethod
        def holders(_db, _q):
            return []

        @staticmethod
        def blockers(_db, t, _h):
            if t["id"] == "codefix1-r1":
                return ["code dependency dep is done but its commits (lane lane1) are not on the base"]
            return []

        @staticmethod
        def claim_overlap(_a, _b):
            return False

    waiting = set()
    runnable = fr.servbot_runnable(db_path, "mml", tmp_path / "events.log", core=_FakeCore(), now=NOW, waiting=waiting)
    assert ("codefix1-r1" in (set(runnable) | waiting)) == live
