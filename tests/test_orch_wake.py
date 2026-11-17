"""tools/orch_wake.py: the orchestrator's zero-token wait, which handles a passed lane-tip test and a P2/P3 review itself."""
import fcntl
import json
import os
import sys
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
import orch_wake as ow  # noqa: E402

REVIEW = """# m7-pcplay61 r1 review

## Findings

1. **P2 — Correct the weapon claim in the new input file.** `config/pc_play_train.press:1` calls this fight buster only.

2. **[P3] Carry the inherited-forge disclosure.** `config/release_milestones.yaml:12603` omits the forge.

VERDICT: CHANGES REQUESTED
REVIEW: DONE
"""
HELD = ("lane3 5c2409fe7 j1319 segroute75-77 (Woods won) HELD: segroute77 review CHANGES REQUESTED (P2 x) fix later; j1319 PASS\n"
        "lane6 131961073 j1328 pcplay61 (street 3's train) HELD: waiting for pcplay61 review + j1328\n")
BRIEF = "# Task m7-pcplay62\n**Start:** pcplay61's review (`/x/.team/m7-pcplay61-r1-review.md`, once it exists).\nDo:\n0. Review findings, own commits.\n1. The engine.\n"


@pytest.mark.parametrize("task_id, short", [
    ("mml-m7-pcplay61-r1-review", "pcplay61"), ("mml-m7-segroute92-r1", "segroute92"), ("mml-m7-permabs1-r1-review2", "permabs1"),
    ("m7-frc4-r12", "frc4"), ("odd", "odd"),
])
def test_short_name(task_id, short):
    assert ow.short_name(task_id) == short


def test_parse_review_reads_verdict_and_finding_titles():
    verdict, done, findings = ow.parse_review(REVIEW)
    assert (verdict, done) == ("CHANGES REQUESTED", True)
    assert findings == [("P2", "Correct the weapon claim in the new input file.", "config/pc_play_train.press:1"),
                        ("P3", "Carry the inherited-forge disclosure.", "config/release_milestones.yaml:12603")]


@pytest.mark.parametrize("line, pri", [
    ("- **P1 — Replace the raw saved counter pointers before promoting.** `src/main/game_8003B5B4.c:37`", "P1"),
    ("1. [P2] `docs/pc-stagepics.md:21` and `docs/pc-stagepics.md:28`: apply the rule", "P2"),
    ("2. **P3: a stale forge reference was copied into a new press header** (`config/a.press:6-7`)", "P3"),
    ("1. (P3, non-blocking) `docs/pc-playthrough.md:5641` — the summary still says", "P3"),
])
def test_parse_review_finding_shapes(line, pri):
    assert [f[0] for f in ow.parse_review(line)[2]] == [pri]


@pytest.mark.parametrize("line", [
    "The lowram2 P2 is resolved in the expressly authorized report.",
    "- pcplay51 P2 is fixed in its own commit: museum milestone evidence",
    "No actionable findings. The r1 P1 is resolved.",
    "- P-S90's buster levels corrected",
])
def test_parse_review_ignores_prose_that_mentions_a_priority(line):
    assert ow.parse_review(line)[2] == []


def test_parse_review_without_done_line_and_last_verdict_wins():
    assert ow.parse_review("VERDICT: APPROVE\n")[:2] == ("APPROVE", False)
    assert ow.parse_review("VERDICT: APPROVE\nREVIEW: DONE\nVERDICT: CHANGES REQUESTED\n")[:2] == ("CHANGES REQUESTED", False)
    assert ow.parse_review("no verdict here\n")[0] is None


def test_mark_job_pass_forms():
    text, hit = ow.mark_job_pass(HELD, "j1328")
    assert hit and "HELD: waiting for pcplay61 review; j1328 PASS\n" in text and text.splitlines()[0] == HELD.splitlines()[0]
    text, hit = ow.mark_job_pass("lane6 abc j7 x HELD: y fix in z; j7 pending\n", "j7")
    assert hit and text == "lane6 abc j7 x HELD: y fix in z; j7 PASS\n"
    assert ow.mark_job_pass(text, "j7") == (text, True)                          # already marked: unchanged
    assert ow.mark_job_pass("lane6 abc j7 x HELD: y\n", "j7") == ("lane6 abc j7 x HELD: y; j7 PASS\n", True)
    assert ow.mark_job_pass("lane6 abc j71 x HELD: y; j71 pending\n", "j7") == ("lane6 abc j71 x HELD: y; j71 pending\n", False)


def test_hold_review_rewrites_only_the_lanes_waiting_line():
    findings = ow.parse_review(REVIEW)[2]
    text, hit = ow.hold_review(HELD, "lane6", "pcplay61", findings, "pcplay62", lambda job: "pending")
    assert hit and text.splitlines()[0] == HELD.splitlines()[0]
    assert text.splitlines()[1] == ("lane6 131961073 j1328 pcplay61 (street 3's train) HELD: pcplay61 review CHANGES REQUESTED (P2 Correct the weapon "
                                    "claim in the new input file; P3 Carry the inherited-forge disclosure) fix in pcplay62; j1328 pending")
    passed, _ = ow.mark_job_pass(HELD, "j1328")                                  # the test passed before the review ended
    text, hit = ow.hold_review(passed, "lane6", "pcplay61", findings, "pcplay62", lambda job: pytest.fail("the line already says PASS"))
    assert hit and text.splitlines()[1].endswith("fix in pcplay62; j1328 PASS")
    assert ow.hold_review(HELD, "lane3", "pcplay61", findings, "pcplay62", lambda job: "PASS")[1] is False
    assert ow.hold_review(HELD, "lane6", "pcplay60", findings, "pcplay62", lambda job: "PASS")[1] is False


def test_fold_brief():
    findings = ow.parse_review(REVIEW)[2]
    text, how = ow.fold_brief(BRIEF, "pcplay61", "/x/.team/m7-pcplay61-r1-review.md", findings)
    rows = text.split("\n")
    assert how == "folded" and rows[3] == "0. Review findings, own commits." and rows[5] == "1. The engine."
    assert rows[4].startswith("0b. **pcplay61 review (CHANGES REQUESTED), titles folded in by tools/orch_wake.py:** P2: Correct the weapon claim")
    assert "(`config/pc_play_train.press:1`)" in rows[4] and rows[4].endswith("The full findings: `/x/.team/m7-pcplay61-r1-review.md`. Own commits.")
    assert ow.fold_brief(text, "pcplay61", "/x/.team/m7-pcplay61-r1-review.md", findings) == (text, "already")
    named = BRIEF.replace("0. Review findings, own commits.\n", "")
    assert ow.fold_brief(named, "pcplay61", "/x/.team/m7-pcplay61-r1-review.md", findings) == (named, "named")
    assert ow.fold_brief("# no word of it\n", "pcplay61", "/x/.team/m7-pcplay61-r1-review.md", findings)[1] is None


def test_report_head(tmp_path):
    r = tmp_path / "r.md"
    r.write_text("# report\n\n## Summary\n- one\n" + "filler\n" * 20 + "Tested: abc (make check)\nmore\nSTATUS: DONE\n")
    rows = ow.report_head(r, lines=4)
    assert rows == [f"  report {r}", "  | # report", "  | ## Summary", "  | - one", "  | Tested: abc (make check)", "  | STATUS: DONE"]
    assert ow.report_head(tmp_path / "none.md")[0].startswith(f"  report {tmp_path / 'none.md'}: ")


class FakeShell:
    """Servbot and Herdr as dicts the test edits between polls."""

    def __init__(self):
        self.tasks, self.jobs, self.shown, self.status, self.visible, self.merging = {}, {}, {}, {}, {}, False
        self.tips, self.automerging = [], False

    def servbot_json(self, *args):
        if args[:1] == ("ls",):
            return [t for t in self.tasks.values() if t["state"] not in ("done", "cancelled")]
        if args[:2] == ("job", "ls"):
            return [j for j in self.jobs.values() if j["state"] == "open"]
        if args[:2] == ("job", "show"):
            return self.jobs.get(args[2])
        if args[:2] == ("tip", "ls"):
            return self.tips
        if args[:1] == ("show",):
            t = self.tasks.get(args[1])
            return {"task": t} if t else None
        raise AssertionError(args)

    def agent_status(self, pane):
        return self.status.get(pane, "working")

    def agent_visible(self, pane):
        return self.visible.get(pane, "")

    def merge_running(self):
        return self.merging

    def automerge_running(self):
        return self.automerging


def task(tid, state="running", role="code", lane="lane6", **kw):
    return dict({"id": tid, "state": state, "role": role, "lane": lane, "deps": [], "of": None, "pane": None, "note": None, "report": None,
                 "brief": None}, **kw)


@pytest.fixture
def world(tmp_path):
    orch = tmp_path / ".team/orch"
    (orch / "scratch-1110").mkdir(parents=True)
    (tmp_path / ".git").mkdir()
    (orch / "held-tips.txt").write_text(HELD)
    review, brief = tmp_path / ".team/m7-pcplay61-r1-review.md", tmp_path / ".team/m7-pcplay62-r1-task.md"
    brief.write_text(BRIEF)
    sh = FakeShell()
    sh.tasks = {
        "mml-m7-pcplay61-r1": task("mml-m7-pcplay61-r1", state="done", report=str(tmp_path / ".team/m7-pcplay61-r1-report.md")),
        "mml-m7-pcplay61-r1-review": task("mml-m7-pcplay61-r1-review", role="review", lane=None, of="mml-m7-pcplay61-r1", report=str(review),
                                           deps=["mml-m7-pcplay61-r1"]),
        "mml-m7-pcplay62-r1": task("mml-m7-pcplay62-r1", state="queued", deps=["mml-m7-pcplay61-r1-review"], brief=str(brief)),
    }
    sh.jobs = {"j1328": {"id": "j1328", "state": "open", "task": None, "result": None, "handle": {"args": {"rev": "131961073abcdef"}}}}
    clock = [1_000_000.0]
    w = ow.Watcher(sh, root=tmp_path, now=lambda: clock[0])
    return sh, w, tmp_path, clock, review, brief


def finish_review(sh, review, text=REVIEW):
    review.write_text(text)
    sh.tasks["mml-m7-pcplay61-r1-review"]["state"] = "done"


def test_nothing_happening_is_no_wake_and_saves_the_sets(world):
    sh, w, root, *_ = world
    assert w.poll() is None
    st = json.loads((root / ".team/orch/wake-state.json").read_text())
    assert st["tasks"] == ["mml-m7-pcplay61-r1-review", "mml-m7-pcplay62-r1"] and st["jobs"] == ["j1328"]


def test_passed_lane_tip_test_is_marked_without_a_wake(world):
    sh, w, root, *_ = world
    sh.jobs["j1328"].update(state="done", result="farmtest 131961073abcdef: PASS (logs: /x)")
    assert w.poll() is None
    assert (root / ".team/orch/held-tips.txt").read_text().splitlines()[1].endswith("HELD: waiting for pcplay61 review; j1328 PASS")
    assert "j1328 PASS (131961073): marked on its held-tips.txt line" in (root / ".team/orch/wake-events.log").read_text()
    assert w.poll() is None                                                      # reported once only


def test_failed_lane_tip_test_wakes(world):
    sh, w, root, *_ = world
    sh.jobs["j1328"].update(state="done", result="farmtest 131961073abcdef: FAIL pc-test-farm")
    text = w.poll()
    assert text.startswith("JOB FINISHED ") and "j1328: did not PASS" in text and "FAIL pc-test-farm" in text
    assert (root / ".team/orch/held-tips.txt").read_text() == HELD


def test_passed_test_of_a_pending_merge_is_left_to_automerge_and_an_unknown_one_wakes(world):
    sh, w, root, *_ = world
    (root / ".team/orch/held-tips.txt").write_text("")
    (root / ".team/orch/pending-merges.txt").write_text("lane6 131961073abcdef j1328 Merge lane6: pcplay61\n")
    sh.jobs["j1328"].update(state="done", result="farmtest 131961073abcdef: PASS")
    assert w.poll() is None and "automerge.sh takes it" in (root / ".team/orch/wake-events.log").read_text()
    sh.jobs["j9"] = {"id": "j9", "state": "open", "task": None, "result": None, "handle": {}}
    assert w.poll() is None
    sh.jobs["j9"].update(state="done", result="farmtest 0: PASS")
    assert "j9: PASS, but neither held-tips.txt nor pending-merges.txt names it" in w.poll()


def test_p2_p3_review_is_folded_into_the_follow_up_without_a_wake(world):
    sh, w, root, clock, review, brief = world
    finish_review(sh, review)
    assert w.poll() is None
    assert "0b. **pcplay61 review (CHANGES REQUESTED)" in brief.read_text()
    held = (root / ".team/orch/held-tips.txt").read_text().splitlines()
    assert held[0] == HELD.splitlines()[0] and "HELD: pcplay61 review CHANGES REQUESTED (P2 Correct the weapon claim" in held[1]
    assert held[1].endswith("fix in pcplay62; j1328 pending")
    # the job passing later completes the line, still with no wake; the next real wake lists both
    sh.jobs["j1328"].update(state="done", result="farmtest 131961073abcdef: PASS")
    assert w.poll() is None
    assert (root / ".team/orch/held-tips.txt").read_text().splitlines()[1].endswith("fix in pcplay62; j1328 PASS")
    sh.tasks["mml-m7-pcplay62-r1"]["state"] = "done"
    text = w.poll()
    assert text.startswith("FINISHED ") and "mml-m7-pcplay62-r1 (done, lane6)" in text
    handled = text.split("Handled without waking since the last wake:\n")[1].splitlines()
    assert len(handled) == 2 and "pcplay61 review CHANGES REQUESTED" in handled[0] and "j1328 PASS" in handled[1]


@pytest.mark.parametrize("change, why", [
    (lambda sh, review, brief, root: finish_review(sh, review, "No findings.\n\nVERDICT: APPROVE\nREVIEW: DONE\n"), "APPROVE is a merge decision"),
    (lambda sh, review, brief, root: finish_review(sh, review, REVIEW.replace("**P2 —", "**P1 —")), "a P0/P1 finding"),
    (lambda sh, review, brief, root: finish_review(sh, review, "It is wrong.\n\nVERDICT: CHANGES REQUESTED\nREVIEW: DONE\n"), "no finding line parsed"),
    (lambda sh, review, brief, root: finish_review(sh, review, REVIEW.replace("REVIEW: DONE\n", "")), "the review did not finish with a verdict"),
    (lambda sh, review, brief, root: (finish_review(sh, review), sh.tasks.pop("mml-m7-pcplay62-r1")), "0 live coder tasks on lane lane6"),
    (lambda sh, review, brief, root: (finish_review(sh, review), brief.write_text("# nothing about it\n")), "mml-m7-pcplay62-r1's brief neither names the review file"),
    (lambda sh, review, brief, root: (finish_review(sh, review), (root / ".team/orch/held-tips.txt").write_text("")), "no open tip names mml-m7-pcplay61-r1, and held-tips.txt has no"),
    (lambda sh, review, brief, root: (finish_review(sh, review), sh.jobs["j1328"].update(state="done", result="x: FAIL")),
     "the lane-tip farm test of the held tip failed"),
])
def test_every_other_review_wakes_with_its_digest_and_changes_nothing(world, change, why):
    sh, w, root, clock, review, brief = world
    change(sh, review, brief, root)
    held_before, brief_before = (root / ".team/orch/held-tips.txt").read_text(), brief.read_text()
    text = w.poll()
    assert text.startswith("FINISHED ") and "mml-m7-pcplay61-r1-review (done): VERDICT" in text and f"not handled here: {why}" in text
    assert (root / ".team/orch/held-tips.txt").read_text() == held_before and brief.read_text() == brief_before


def test_finished_coder_task_wakes_with_its_report_head(world):
    sh, w, root, *_ = world
    sh.tasks["mml-m7-pcplay62-r1"].update(state="running", report=str(root / ".team/rep.md"))
    (root / ".team/rep.md").write_text("# m7-pcplay62 r1 report\n## Summary\n- street 3 cleared\nSTATUS: DONE\n")
    assert w.poll() is None
    sh.tasks["mml-m7-pcplay62-r1"]["state"] = "done"
    text = w.poll()
    assert "mml-m7-pcplay62-r1 (done, lane6)" in text and "  | - street 3 cleared" in text and "  | STATUS: DONE" in text


def test_event_between_two_runs_is_reported_by_the_next_run(world):
    sh, w, root, clock, review, brief = world
    assert w.poll() is None
    sh.tasks["mml-m7-pcplay62-r1"]["state"] = "done"                             # finishes while no wake runs
    sh.jobs["j1328"].update(state="done", result="farmtest 1: FAIL")
    text = ow.Watcher(sh, root=root, now=lambda: clock[0]).poll()
    assert "FINISHED " in text and "mml-m7-pcplay62-r1 (done, lane6)" in text and "JOB FINISHED " in text and "j1328: did not PASS" in text


def test_wake2_state_is_read_once_at_the_switch_over(world):
    sh, w, root, clock, *_ = world
    (root / ".team/orch/scratch-1110/wake2.state").write_text("mml-m7-pcplay61-r1\nmml-m7-pcplay62-r1\n")
    text = ow.Watcher(sh, root=root, now=lambda: clock[0]).poll()                # pcplay61 left the live set since wake2 last looked
    assert "mml-m7-pcplay61-r1 (done, lane6)" in text


def test_merge_open_and_automerge_and_timeout(world):
    sh, w, root, clock, *_ = world
    am = root / ".team/orch/scratch-1110/am-1200.log"
    am.write_text("x\nAUTOMERGE merged lane6 131961073\n")
    os.utime(am, (clock[0] - 10, clock[0] - 10))
    assert w.poll() is None                                                      # older than this run
    os.utime(am, (clock[0] + 5, clock[0] + 5))
    assert w.poll().splitlines()[:2] == [w.poll().splitlines()[0], "x"] and w.poll().startswith("AUTOMERGE ")
    am.unlink()
    (root / ".git/MERGE_HEAD").write_text("abc\n")
    sh.merging = True
    assert w.poll() is None                                                      # mergetip.sh is still at it
    sh.merging = False
    assert w.poll().startswith("MERGE OPEN ")
    (root / ".git/MERGE_HEAD").unlink()
    clock[0] += 10800
    assert w.poll().startswith("TIMEOUT ") and "mml-m7-pcplay61-r1-review running" in w.poll()


def test_stalled_pane_after_15_idle_polls_but_not_while_it_waits_on_its_own_shell(world):
    sh, w, root, *_ = world
    sh.tasks["mml-m7-pcplay62-r1"].update(state="running", pane="mml-coder6")
    sh.status["mml-coder6"], sh.visible["mml-coder6"] = "idle", "⎿ 1 shell still running\n"
    assert all(w.poll() is None for _ in range(20))
    sh.visible["mml-coder6"] = "API Error 403\n> \n"
    assert all(w.poll() is None for _ in range(14))
    text = w.poll()
    assert text.startswith("STALLED ") and "mml-m7-pcplay62-r1 on mml-coder6 is idle for 15 polls" in text and "API Error 403" in text


def test_dry_run_changes_no_file(world, capsys):
    sh, _, root, clock, review, brief = world
    w = ow.Watcher(sh, root=root, now=lambda: clock[0], dry_run=True)
    finish_review(sh, review)
    sh.jobs["j1328"].update(state="done", result="farmtest 1: PASS")
    assert w.poll() is None
    assert (root / ".team/orch/held-tips.txt").read_text() == HELD and brief.read_text() == BRIEF
    assert not (root / ".team/orch/wake-state.json").exists() and not (root / ".team/orch/wake-events.log").exists()
    assert "dry-run, would log:" in capsys.readouterr().out


def a_tip(**kw):
    return dict({"id": "t7", "lane": "lane6", "rev": "131961073abcdef", "job": "j1328", "tasks": ["mml-m7-pcplay61-r1"], "fixes": [], "title": "street 3",
                 "status": "waiting", "test": "pending", "why": "test j1328 is running"}, **kw)


def test_with_a_tip_a_passed_test_and_an_approve_need_no_wake_and_no_text_file(world):
    sh, w, root, clock, review, brief = world
    (root / ".team/orch/held-tips.txt").write_text("")
    sh.tips = [a_tip(test="passed", why="mml-m7-pcplay61-r1-review (the review of mml-m7-pcplay61-r1) is not finished")]
    sh.jobs["j1328"].update(state="done", result="farmtest 131961073abcdef: PASS")
    assert w.poll() is None
    assert "j1328 PASS (131961073): tip t7 of lane6 is waiting" in (root / ".team/orch/wake-events.log").read_text()
    sh.tips = [a_tip(status="ready", test="passed", why="")]
    finish_review(sh, review, "1. **P3 — A header typo.** `config/a.press:1`\n\nVERDICT: APPROVE\nREVIEW: DONE\n")
    sh.automerging = True
    assert w.poll() is None
    log = (root / ".team/orch/wake-events.log").read_text()
    assert "pcplay61 review APPROVE: tip t7 of lane6 is ready; the review's notes: P3 A header typo." in log
    assert (root / ".team/orch/held-tips.txt").read_text() == ""


def test_with_a_tip_a_p2_review_is_folded_without_a_held_line_and_a_failed_test_wakes(world):
    sh, w, root, clock, review, brief = world
    (root / ".team/orch/held-tips.txt").write_text("")
    sh.tips = [a_tip(status="held", why="the review asked for changes")]
    finish_review(sh, review)
    assert w.poll() is None and "0b. **pcplay61 review (CHANGES REQUESTED)" in brief.read_text()
    assert (root / ".team/orch/held-tips.txt").read_text() == ""
    sh.tips = [a_tip(status="failed", test="failed", why="test j1328 failed")]
    sh.jobs["j1328"].update(state="failed", result="farmtest 131961073abcdef exit 1: FAIL")
    text = w.poll()
    assert text.startswith("JOB FINISHED ") and "j1328: did not PASS (tip t7 of lane6)" in text


def test_a_ready_tip_nobody_merges_wakes_after_five_polls(world):
    sh, w, root, *_ = world
    sh.tips = [a_tip(status="ready", test="passed", why="")]
    sh.automerging = True
    assert all(w.poll() is None for _ in range(8))                               # an automerge is there to take it
    sh.automerging = False
    text = w.poll()
    assert text.startswith("TIP READY ") and "no automerge runs" in text and "t7 lane6 131961073 street 3" in text
    assert all(w.poll() is None for _ in range(4)) and w.poll().startswith("TIP READY ")   # and again five polls later, not every minute


def test_a_finished_coder_task_shows_the_lanes_tip_or_how_to_add_one(world):
    sh, w, root, *_ = world
    sh.tasks["mml-m7-pcplay62-r1"].update(state="running")
    assert w.poll() is None
    sh.tasks["mml-m7-pcplay62-r1"]["state"] = "done"
    sh.tips = [a_tip()]
    text = w.poll()
    assert "  tip: t7 131961073 waiting (mml-m7-pcplay61-r1)" in text
    assert "  no tip names it yet: servbot tip add --lane lane6 --rev SHA --task mml-m7-pcplay62-r1 --test --title TEXT" in text


def test_an_automerge_log_beside_the_state_files_is_seen(world):
    sh, w, root, clock, *_ = world
    am = root / ".team/orch/am-1115-2100.log"
    am.write_text("AUTOMERGE merged lane6 131961073 (tip t7) as abc1234\n")
    os.utime(am, (clock[0] + 5, clock[0] + 5))
    assert w.poll().splitlines()[1] == "AUTOMERGE merged lane6 131961073 (tip t7) as abc1234"


def test_a_gate_that_ends_wakes_with_its_verdict_only_once_the_lock_is_free(world):
    sh, w, root, clock, *_ = world
    log, lockf = root / ".team/orch/gate127.log", root / ".team/orch/gate.lock"
    gate = open(lockf, "w")
    gate.write("127 pid 1 started\n")
    gate.flush()
    fcntl.flock(gate, fcntl.LOCK_EX)                                             # gate.sh runs
    log.write_text("building\n")
    os.utime(log, (clock[0] + 5, clock[0] + 5))
    assert w.poll() is None                                                      # still running
    log.write_text("building\nGATE60 GREEN 3a137ee\n")
    os.utime(log, (clock[0] + 6, clock[0] + 6))
    assert w.poll() is None                                                      # the verdict line is there, the lock not yet free
    fcntl.flock(gate, fcntl.LOCK_UN)
    gate.close()
    assert w.poll().splitlines()[0] == "GATE 127 GREEN 3a137ee"


@pytest.mark.parametrize("text, first, last", [
    ("make: *** [check] Error 1\nGATE60 FAILED\n", "GATE 127 FAILED", "  make: *** [check] Error 1"),
    ("building\nninja: build stopped\n", "GATE 127 ENDED without its last line (the gate died?)", "  ninja: build stopped"),
])
def test_a_failed_or_dead_gate_wakes_with_its_last_lines(world, text, first, last):
    sh, w, root, clock, *_ = world
    log = root / ".team/orch/gate127.log"
    log.write_text(text)
    os.utime(log, (clock[0] + 5, clock[0] + 5))
    lines = w.poll().splitlines()
    assert lines[0] == first and lines[-1] == last and "GATE60" not in lines
    assert w.poll() is None                                                      # said once (the old code said it again)


def test_an_old_gate_log_and_other_gate_files_wake_nobody(world):
    sh, w, root, clock, *_ = world
    old, other = root / ".team/orch/gate126.log", root / ".team/orch/gate.lock"
    old.write_text("GATE60 GREEN 1bef1fb\n")
    os.utime(old, (clock[0] - 10, clock[0] - 10))                                # before this run: reported by an earlier one
    other.write_text("126 pid 1\n")
    os.utime(other, (clock[0] + 5, clock[0] + 5))
    assert w.poll() is None


def gate_log(root, n, text, mtime):
    log = root / f".team/orch/gate{n}.log"
    log.write_text(text)
    os.utime(log, (mtime, mtime))
    return log


def test_a_gate_ending_while_automerge_also_completes_survives_a_restart_and_is_said_once(world):
    sh, w, root, clock, *_ = world
    gate_log(root, 127, "building\nGATE60 GREEN 3a137ee\n", clock[0] + 5)        # the gate ended ...
    am = root / ".team/orch/am-1117-0400.log"
    am.write_text("AUTOMERGE merged lane6 131961073 (tip t7) as abc1234\n")
    os.utime(am, (clock[0] + 8, clock[0] + 8))                                   # ... and an automerge finished before the next poll
    clock[0] += 10
    lines = w.poll().splitlines()
    assert lines[0].startswith("AUTOMERGE") and "GATE 127 GREEN 3a137ee" in lines   # one wake carries both
    clock[0] += 10
    w2 = ow.Watcher(sh, root=root, now=lambda: clock[0])                         # the watcher restarts
    again = w2.poll()
    assert again is None or "GATE 127" not in again                              # not said twice


def test_a_gate_after_a_wake_for_another_event_is_not_lost_on_restart(world):
    sh, w, root, clock, *_ = world
    gate_log(root, 128, "building\nGATE60 FAILED\n", clock[0] + 5)
    lockf = root / ".team/orch/gate.lock"
    held = open(lockf, "w")
    held.write("128 pid 1\n")
    held.flush()
    fcntl.flock(held, fcntl.LOCK_EX)                                             # a child of the finished gate still holds the lock
    am = root / ".team/orch/am-1117-0410.log"
    am.write_text("AUTOMERGE merge FAILED lane6 131961073 (tip t7): conflict\n")
    os.utime(am, (clock[0] + 8, clock[0] + 8))
    clock[0] += 10
    first = w.poll().splitlines()
    assert first[0].startswith("AUTOMERGE") and not any(x.startswith("GATE") for x in first)   # the lock is held: not yet
    clock[0] += 10                                                               # the wake saved last_poll past the gate log
    fcntl.flock(held, fcntl.LOCK_UN)
    held.close()
    w2 = ow.Watcher(sh, root=root, now=lambda: clock[0])                         # restart
    lines = w2.poll().splitlines()
    assert lines[0] == "GATE 128 FAILED" and sum(x.startswith("GATE 128") for x in lines) == 1
    clock[0] += 10
    w3 = ow.Watcher(sh, root=root, now=lambda: clock[0])
    again = w3.poll()
    assert again is None or "GATE 128" not in again                              # once, not twice


def test_two_gates_pending_are_both_said_in_one_wake(world):
    sh, w, root, clock, *_ = world
    gate_log(root, 127, "GATE60 GREEN 1111111\n", clock[0] + 5)
    gate_log(root, 128, "GATE60 GREEN 2222222\n", clock[0] + 7)
    clock[0] += 10
    lines = w.poll().splitlines()
    assert [x for x in lines if x.startswith("GATE")] == ["GATE 127 GREEN 1111111", "GATE 128 GREEN 2222222"]
    assert w.poll() is None
