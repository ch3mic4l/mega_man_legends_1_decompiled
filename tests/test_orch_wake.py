"""tools/orch_wake.py: the orchestrator's zero-token wait, which handles a passed lane-tip test and a tipped APPROVE itself;
every CHANGES REQUESTED review wakes it (no folding into a follow-up, user 2026-11-17)."""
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
    ("- **P1 — Replace the raw saved counter pointers before promoting.** `src/main/stage_choice_setup.c:37`", "P1"),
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
        self.prereview = {}                                  # code task -> Servbot's `prereview` row (`servbot show --json`: pre_review)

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
            return {"task": t, "pre_review": self.prereview.get(args[1])} if t else None
        raise AssertionError(args)

    def agent_status(self, pane):
        return self.status.get(pane, "working")

    def agent_visible(self, pane):
        return self.visible.get(pane, "")

    def merge_running(self):
        return self.merging

    def check_settings(self, root, now, save):                   # tests/test_staleset.py runs the real one through the poll
        return ow.staleset.Result("stopped", None)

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


def test_p2_p3_review_wakes_with_its_findings_and_the_held_follow_up_and_writes_nothing(world):
    sh, w, root, clock, review, brief = world
    finish_review(sh, review)
    text = w.poll()
    assert text.startswith("FINISHED ") and "mml-m7-pcplay61-r1-review (done): VERDICT CHANGES REQUESTED" in text
    assert "  P2: Correct the weapon claim in the new input file." in text and "  P3: Carry the inherited-forge disclosure." in text
    assert ("  Servbot holds mml-m7-pcplay62-r1 (queued --after this review): queue a fix round with its own review, then "
            "`servbot after mml-m7-pcplay62-r1 --drop mml-m7-pcplay61-r1-review --add <the fix round's review>`") in text
    assert "not handled here: CHANGES REQUESTED: a fix round is its own task with its own review" in text
    assert brief.read_text() == BRIEF and (root / ".team/orch/held-tips.txt").read_text() == HELD
    assert not (root / ".team/orch/wake-events.log").exists()
    assert w.poll() is None                                                      # reported once only


def test_changes_requested_with_no_follow_up_says_so(world):
    sh, w, root, clock, review, brief = world
    finish_review(sh, review)
    sh.tasks.pop("mml-m7-pcplay62-r1")
    text = w.poll()
    assert "  no live task is queued --after this review" in text and "Servbot holds" not in text


@pytest.mark.parametrize("change, why", [
    (lambda sh, review, brief, root: finish_review(sh, review, "No findings.\n\nVERDICT: APPROVE\nREVIEW: DONE\n"), "APPROVE is a merge decision"),
    (lambda sh, review, brief, root: finish_review(sh, review, REVIEW.replace("**P2 —", "**P1 —")), "CHANGES REQUESTED: a fix round is its own task"),
    (lambda sh, review, brief, root: finish_review(sh, review, "It is wrong.\n\nVERDICT: CHANGES REQUESTED\nREVIEW: DONE\n"), "CHANGES REQUESTED, and no finding line parsed"),
    (lambda sh, review, brief, root: finish_review(sh, review, REVIEW.replace("REVIEW: DONE\n", "")), "the review did not finish with a verdict"),
    (lambda sh, review, brief, root: (finish_review(sh, review), sh.tasks.pop("mml-m7-pcplay62-r1")), "CHANGES REQUESTED: a fix round is its own task"),
    (lambda sh, review, brief, root: (finish_review(sh, review), (root / ".team/orch/held-tips.txt").write_text("")), "CHANGES REQUESTED: a fix round"),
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


CODEX_LIMIT = ("• Ran git status\n\n■ You’ve hit your usage limit. Visit https://chatgpt.com/settings/\nusage to purchase more credits or try again at "
               "Dec 9th, 2026 11:27\nPM.\n\n\n› Ask Codex to do anything\n\n  GPT-6.2-Astra max · ~/MML1-lane8\n")


@pytest.mark.parametrize("text,line", [
    (CODEX_LIMIT, "You’ve hit your usage limit. Visit https://chatgpt.com/settings/ usage to purchase more credits or try again at Dec 9th, 2026 11:27 PM."),
    ("  ⎿\xa0 You've hit your weekly limit · resets 1pm\n\n❯\n", "You've hit your weekly limit · resets 1pm"),
    ("● You're out of extra usage · resets 3pm\n", "You're out of extra usage · resets 3pm"),
    # the status texts of Claude Code 2.1.337 (review m7-waitlimit1 finding 1)
    ("● Usage limit reached\n", "Usage limit reached"),
    ("Usage limit reached · set to continue automatically at 3pm\n", "Usage limit reached · set to continue automatically at 3pm"),
    ("  Usage limit reached again · set to continue automatically at 3pm\n", "Usage limit reached again · set to continue automatically at 3pm"),
    ("  ⎿\xa0 Fable limit reached · continuing on Opus 5.5 uses usage credits\n", "Fable limit reached · continuing on Opus 5.5 uses usage credits"),
    ("● Usage limit reached again · resets 3pm\n", "Usage limit reached again · resets 3pm"),
    ("● Usage limit reached texts now match\n", None),                                       # a message that begins with the words (review m7-waitlimit2)
    ("● The wake says Usage limit reached when a pane stops on its limit\n", None),          # the same words mid-sentence
    ("Context limit reached · /clear to continue\n", None),                                 # stuck, but not on usage: STALLED says it
    ("Fast limit reached, fast mode paused · resets in 10m\n", None),
    ("  the regex looks for You've hit your usage limit\n", None),                        # prose that quotes it
    ("You've used 90% of your weekly limit\n", None),                                      # a warning, the pane still works
    (CODEX_LIMIT + "later work\n" * 15, None),                                             # history
    ("", None)])
def test_limit_line(text, line):
    assert ow.limit_line(text) == line


def limited_world(world):
    sh, w, root, clock, *_ = world
    sh.tasks["mml-m7-pcplay62-r1"].update(state="running", pane="mml-coder8")
    sh.status["mml-coder8"], sh.visible["mml-coder8"] = "idle", CODEX_LIMIT
    return sh, w, root, clock


def test_a_limited_pane_wakes_once_also_over_a_restart_and_stalls_again_when_the_text_goes(world):
    sh, w, root, clock = limited_world(world)
    text = w.poll()
    assert text.startswith("LIMITED ") and "mml-m7-pcplay62-r1 on mml-coder8: You’ve hit your usage limit" in text and "STALLED" not in text
    assert all(w.poll() is None for _ in range(40))
    w = ow.Watcher(sh, root=root, now=lambda: clock[0])                                     # every wake ends the process
    assert all(w.poll() is None for _ in range(40))
    sh.visible["mml-coder8"] = ""                                                           # a failed Herdr read is no news
    assert all(w.poll() is None for _ in range(20))
    sh.visible["mml-coder8"] = "> \n"
    assert all(w.poll() is None for _ in range(14))
    assert w.poll().startswith("STALLED ")


def test_a_pane_that_worked_again_and_hits_the_limit_again_wakes_again(world):
    sh, w, *_ = limited_world(world)
    assert w.poll().startswith("LIMITED ")
    sh.status["mml-coder8"] = "working"
    assert w.poll() is None
    sh.status["mml-coder8"] = "idle"
    assert w.poll().startswith("LIMITED ")


def test_another_task_on_a_limited_pane_wakes_again(world):
    sh, w, root, clock = limited_world(world)
    assert "mml-m7-pcplay62-r1 on mml-coder8" in w.poll()
    assert all(w.poll() is None for _ in range(20))                                         # the same task stays silent
    sh.tasks["mml-m7-pcplay62-r1"].update(state="queued", pane=None)
    sh.tasks["mml-z"] = task("mml-z", pane="mml-coder8")
    text = w.poll()
    assert text.startswith("LIMITED ") and "mml-z on mml-coder8" in text and "pcplay62" not in text
    w = ow.Watcher(sh, root=root, now=lambda: clock[0])
    assert all(w.poll() is None for _ in range(20))


def test_an_old_pane_only_limited_state_is_read_and_dropped(world):
    sh, w, root, clock = limited_world(world)
    w.limited = {"mml-coder8"}                                                              # as m7-waitlimit1 saved it
    w._save_state()
    w = ow.Watcher(sh, root=root, now=lambda: clock[0])
    assert w.poll().startswith("LIMITED ") and w.limited == {"mml-m7-pcplay62-r1 mml-coder8"}
    assert all(w.poll() is None for _ in range(20))


def test_a_limited_pane_does_not_hide_another_panes_stall(world):
    sh, w, *_ = limited_world(world)
    sh.tasks["mml-z"] = task("mml-z", pane="mml-coder3")
    sh.status["mml-coder3"], sh.visible["mml-coder3"] = "idle", "> \n"
    assert w.poll().startswith("LIMITED ")
    assert all(w.poll() is None for _ in range(13))
    text = w.poll()
    assert text.startswith("STALLED ") and "mml-z on mml-coder3" in text and "mml-coder8" not in text


def test_dry_run_changes_no_file(world, capsys):
    sh, _, root, clock, review, brief = world
    w = ow.Watcher(sh, root=root, now=lambda: clock[0], dry_run=True)
    finish_review(sh, review)
    sh.jobs["j1328"].update(state="done", result="farmtest 1: PASS")
    assert "VERDICT CHANGES REQUESTED" in w.poll()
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
    finish_review(sh, review, "No findings.\n\nVERDICT: APPROVE\nREVIEW: DONE\n")
    sh.automerging = True
    assert w.poll() is None
    log = (root / ".team/orch/wake-events.log").read_text()
    assert "pcplay61 review APPROVE: tip t7 of lane6 is ready" in log and "carry:" not in log
    assert (root / ".team/orch/held-tips.txt").read_text() == ""


def test_an_approve_with_findings_wakes_with_the_carry_line(world):
    """m7-prereview1 (verdict rule 2026-11-24): lint-only and P3-only reviews end APPROVE and their findings are carried into the lane's next
    brief, so an APPROVE with at least one finding wakes the orchestrator even when an open tip names the task; one with none is logged only."""
    sh, w, root, clock, review, brief = world
    (root / ".team/orch/held-tips.txt").write_text("")
    sh.tips = [a_tip(status="ready", test="passed", why="")]
    finish_review(sh, review, "1. **P3 — A header typo.** `config/a.press:1`\n2. **P3 — A lint line.**\n\nVERDICT: APPROVE\nREVIEW: DONE\n")
    sh.automerging = True
    text = w.poll()
    assert text.startswith("FINISHED ") and "mml-m7-pcplay61-r1-review (done): VERDICT APPROVE" in text
    assert "  P3: A header typo. (config/a.press:1)" in text and "  P3: A lint line." in text and "  tip: t7 lane6 131961073 ready" in text
    assert '\n  carry: the findings go into the lane\'s next brief as "Also first" (verdict rule 2026-11-24)\n' in text
    assert "not handled here: APPROVE with 2 finding(s): the tip goes on as its status says; the findings are carried" in text
    assert brief.read_text() == BRIEF and (root / ".team/orch/held-tips.txt").read_text() == ""
    assert w.poll() is None                                                      # reported once only


def test_an_approve_with_findings_and_no_tip_carries_them_too(world):
    sh, w, root, clock, review, brief = world
    finish_review(sh, review, "1. **P3 — A header typo.** `config/a.press:1`\n\nVERDICT: APPROVE\nREVIEW: DONE\n")
    text = w.poll()
    assert "  carry: the findings go into the lane's next brief" in text and "not handled here: APPROVE is a merge decision" in text


def test_a_pre_review_config_error_after_the_task_finished_wakes_at_once_and_once(world):
    """m7-extfam3 (review m7-extfam2 P2 #1): a pre-review check that cannot start leaves the code task done and its review held, so no
    task leaves the live set. A config error that comes after the code task's completion was already seen must wake at the next poll
    with the task, the exit status and the output file (not at the TIMEOUT), once per row update, across a restart too."""
    sh, w, root, clock, review, brief = world
    sh.tasks["mml-m7-pcplay61-r1-review"]["state"] = "queued"              # held by the check
    assert w.poll() is None                                                # the code task's completion is old news
    row = {"task": "mml-m7-pcplay61-r1", "state": "pending", "tries": 0, "exit": None, "out_path": None, "updated": 5.0}
    sh.prereview["mml-m7-pcplay61-r1"] = row
    assert w.poll() is None                                                # pending: nothing to decide
    row.update(state="config", exit=127, out_path="/x/.team/prereview/mml-m7-pcplay61-r1.out", updated=6.0)
    clock[0] += 60
    text = w.poll()
    assert text.startswith("PRE-REVIEW CONFIG ERROR "), text
    assert ("  mml-m7-pcplay61-r1: its pre-review check could not start (exit 127); output /x/.team/prereview/mml-m7-pcplay61-r1.out"
            in text), text
    assert "its review mml-m7-pcplay61-r1-review stays held and no retry is spent" in text and "TIMEOUT" not in text
    assert w.poll() is None                                                # said once
    w2 = ow.Watcher(sh, root=root, now=lambda: clock[0])
    assert w2.poll() is None                                               # and not again after a restart
    row.update(updated=9.0)                                                # the config was fixed, and the check failed to start again
    assert "mml-m7-pcplay61-r1: its pre-review check could not start (exit 127)" in w2.poll()
    row.update(state="passed", updated=10.0)
    assert w2.poll() is None


def test_with_a_tip_a_p2_review_wakes_and_a_failed_test_wakes(world):
    sh, w, root, clock, review, brief = world
    (root / ".team/orch/held-tips.txt").write_text("")
    sh.tips = [a_tip(status="held", why="the review asked for changes")]
    finish_review(sh, review)
    text = w.poll()
    assert "  tip: t7 lane6 131961073 held (the review asked for changes)" in text and "Servbot holds mml-m7-pcplay62-r1" in text
    assert brief.read_text() == BRIEF and (root / ".team/orch/held-tips.txt").read_text() == ""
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
    assert all(w.poll() is None for _ in range(10))                             # once per tip (m7-slwake1), not every five polls


def test_tip_ready_is_said_once_per_tip_over_restarts_and_again_for_a_new_rev(world):
    """m7-slwake1 item 1: TIP READY repeated about every 5 minutes while a tip waited (48 of 55 such wakes did nothing): each wake
    ends the process and the restarted one counted from zero. Now once per tip and revision, kept in wake-state.json."""
    sh, w, root, clock, *_ = world
    sh.tips = [a_tip(status="ready", test="passed", why="")]
    polls = [w.poll() for _ in range(5)]
    assert polls[-1].startswith("TIP READY ") and polls[:-1] == [None] * 4
    for _ in range(3):                                                           # the wakeloop starts a new process after each wake
        w = ow.Watcher(sh, root=root, now=lambda: clock[0])
        assert all(w.poll() is None for _ in range(6))
    sh.tips = [a_tip(status="ready", test="passed", why="", rev="2222222222abcdef")]   # the tip moved: say it again
    w = ow.Watcher(sh, root=root, now=lambda: clock[0])
    assert [w.poll() for _ in range(5)][-1].startswith("TIP READY ")
    sh.tips = [a_tip(status="waiting")]                                           # left ready, then ready again: said again
    assert w.poll() is None
    sh.tips = [a_tip(status="ready", test="passed", why="", rev="2222222222abcdef")]
    assert [w.poll() for _ in range(5)][-1].startswith("TIP READY ")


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


def test_merge_open_wakes_once_per_merge_head_then_one_reminder_and_again_for_a_new_one(world):
    # m7-retrolint3 (the wake service, 2026-11-17 11:55, 11:56 and 12:06): one conflict woke the orchestrator on every poll
    sh, w, root, clock, *_ = world
    w.poll()                                                                     # the start-up reports (the open job, the tasks) out of the way
    (root / ".git/MERGE_HEAD").write_text("a" * 40 + "\n")
    assert w.poll().startswith("MERGE OPEN ")
    clock[0] += 60
    assert w.poll() is None                                                      # the same conflict, a minute later: no second wake
    clock[0] += 3600
    text = w.poll()
    assert text.startswith("MERGE OPEN ") and "still open after 61 min: reminder" in text
    clock[0] += 60
    assert w.poll() is None
    clock[0] += 3600
    assert w.poll() is None                                                      # review m7-retrolint3 P2: one reminder, no third wake
    w2 = ow.Watcher(sh, root=root, now=lambda: clock[0])                         # a restart keeps what was said, the reminder too
    w2.poll()
    assert w2.poll() is None
    clock[0] += 3600
    assert w2.poll() is None
    (root / ".git/MERGE_HEAD").write_text("b" * 40 + "\n")                       # another merge's conflict
    text = w2.poll()
    assert text.startswith("MERGE OPEN ") and "reminder" not in text
    (root / ".git/MERGE_HEAD").unlink()
    assert w2.poll() is None
    (root / ".git/MERGE_HEAD").write_text("b" * 40 + "\n")                       # resolved, then the same tip conflicts again: a new wake
    assert w2.poll().startswith("MERGE OPEN ")


# --- m7-tiptest1: a NO VERDICT tip test that tools/orch_automerge.py tests again does not wake ------------------------------------------------

NV = "farmtest 131961073abcdef: NO VERDICT: pc-farm-build: queued 14400 s (job x never started) (exit 3) (logs: /w)"


def nv_world(world, automerging=True, retests=None):
    sh, w, root, clock, review, brief = world
    (root / ".team/orch/held-tips.txt").write_text("")
    sh.automerging = automerging
    if retests is not None:
        (root / ".team/orch/retests.json").write_text(json.dumps(retests))
    sh.jobs["j1328"].update(state="failed", result=NV)
    return sh, w, root


def test_a_no_verdict_tip_test_with_a_retest_due_is_logged_not_woken(world):
    sh, w, root = nv_world(world)
    sh.tips = [a_tip(status="failed", test="failed", why="test j1328 failed: " + NV, test_result=NV)]
    assert w.poll() is None
    assert "j1328 NO VERDICT (131961073): tip t7 of lane6: the automerge tests it again" in (root / ".team/orch/wake-events.log").read_text()


def test_a_no_verdict_tip_test_already_relaunched_is_logged_not_woken(world):
    sh, w, root = nv_world(world, retests={"t7": {"jobs": ["j1400"], "said": False}})
    sh.tips = [a_tip(job="j1400", status="waiting", test="pending", why="test j1400 is running")]
    assert w.poll() is None
    assert "tip t7 of lane6 is being tested again as j1400" in (root / ".team/orch/wake-events.log").read_text()


@pytest.mark.parametrize("automerging,retests", [(False, None), (True, {"t7": {"jobs": ["a", "b", "c"], "said": True}}),
                                                  (False, {"t7": {"jobs": ["a", "b", "j1328"], "said": False}}),   # the final attached
                                                  (True, {"t7": {"jobs": ["a", "b", "j1328"], "said": True}})])    # retest, used up
def test_a_no_verdict_with_no_automerge_or_no_retest_left_wakes(world, automerging, retests):
    sh, w, root = nv_world(world, automerging, retests)
    sh.tips = [a_tip(status="failed", test="failed", why="test j1328 failed", test_result=NV)]
    text = w.poll()
    assert text.startswith("JOB FINISHED ") and "j1328: did not PASS (tip t7 of lane6)" in text and "NO VERDICT" in text


def test_a_coder_done_whose_review_is_queued_is_a_note_not_a_wake(world):
    """m7-slwake1 item 2: about 240 of 368 coder-DONE wakes only read and wrote a note (the review was already queued)."""
    sh, w, root, *_ = world
    rep = root / ".team/m7-pcplay61-r1-report.md"
    rep.write_text("# report\n- landed\nSTATUS: DONE\n")
    sh.tasks["mml-m7-pcplay61-r1"]["state"] = "running"
    sh.tasks["mml-m7-pcplay61-r1-review"]["state"] = "queued"
    assert w.poll() is None
    sh.tasks["mml-m7-pcplay61-r1"]["state"] = "done"
    assert w.poll() is None
    log = (root / ".team/orch/wake-events.log").read_text()
    assert "pcplay61 DONE (lane6): review mml-m7-pcplay61-r1-review is queued; report " in log
    finish_review(sh, root / ".team/m7-pcplay61-r1-review.md")                  # the VERDICT wakes, with the note above it
    text = w.poll()
    assert text.startswith("FINISHED ") and "VERDICT CHANGES REQUESTED" in text and "pcplay61 DONE (lane6)" in text


@pytest.mark.parametrize("status, review, why", [
    ("BLOCKED", True, "STATUS BLOCKED: read the report's reason"), (None, True, "STATUS missing"),
    ("DONE", False, "no review is live for it: queue one (`--role review --of mml-m7-pcplay61-r1 --after mml-m7-pcplay61-r1`)"),
])
def test_a_coder_task_still_wakes_when_blocked_or_without_a_queued_review(world, status, review, why):
    sh, w, root, clock, *_ = world
    rep = root / ".team/m7-pcplay61-r1-report.md"
    rep.write_text("# report\n" + (f"STATUS: {status}\n" if status else "no status yet\n"))
    sh.tasks["mml-m7-pcplay61-r1"]["state"] = "running"
    if not review:                                                               # never queued: a fresh world without it
        del sh.tasks["mml-m7-pcplay61-r1-review"]
        sh.tasks["mml-m7-pcplay62-r1"]["deps"] = []
        w = ow.Watcher(sh, root=root, now=lambda: clock[0])
    assert w.poll() is None
    sh.tasks["mml-m7-pcplay61-r1"]["state"] = "done"
    text = w.poll()
    assert text.startswith("FINISHED ") and f"  next: {why}" in text


def test_a_finished_wake_carries_the_task_row_queue_and_next_step(world):
    """m7-slwake1 item 4: a FINISHED wake cost 7.1 requests because the turn re-fetched `servbot ls`, the report and `servbot show`."""
    sh, w, root, clock, review, _ = world
    sh.tasks["mml-m7-pcplay61-r1-review"].update(model="gpt-6.2-sol", pane="mml-reviewer")
    finish_review(sh, review)
    text = w.poll()
    assert "  task: mml-m7-pcplay61-r1-review state=done role=review model=gpt-6.2-sol pane=mml-reviewer of=mml-m7-pcplay61-r1" in text
    assert "  queued after it: mml-m7-pcplay62-r1" in text and "  queue: 1 queued" in text
    assert ("  next: queue a fix round of pcplay61 with its own review, then `servbot after mml-m7-pcplay62-r1 --drop "
            "mml-m7-pcplay61-r1-review --add <the fix round's review>`") in text


def test_an_approve_with_no_tip_names_the_tip_add_as_next_step(world):
    sh, w, root, clock, review, _ = world
    finish_review(sh, review, "VERDICT: APPROVE\nREVIEW: DONE\n")
    text = w.poll()
    assert "  next: `servbot tip add --lane lane6 --rev SHA --task mml-m7-pcplay61-r1 --test --title TEXT`" in text


def test_report_status(tmp_path):
    r = tmp_path / "r.md"
    r.write_text("STATUS: BLOCKED\nreason\nSTATUS: DONE\n")
    assert ow.report_status(r) == "DONE" and ow.report_status(tmp_path / "none.md") is None and ow.report_status(None) is None


AGY_BG_FOOTER = (
    "────────────────────────────────────────────────────────────────────────────────────────\n"
    ">\n"
    "────────────────────────────────────────────────────────────────────────────────────────\n"
    "1 task(s)                                                    auto · Gemini Neon · medium\n"
    "run_command: make pc-test ... running\n"
)

AGY_DONE_FOOTER = (
    "────────────────────────────────────────────────────────────────────────────────────────\n"
    ">\n"
    "────────────────────────────────────────────────────────────────────────────────────────\n"
    "esc to cancel                                                auto · Gemini Neon · medium\n"
)


@pytest.mark.parametrize("visible, expected", [
    (AGY_BG_FOOTER, True),
    ("2 task(s)\nbuild ... running\n", True),
    (AGY_DONE_FOOTER, False),
    ("0 task(s)\nbuild ... running\n", False),
    ("1 task(s)\nbuild ... done\n", False),
    ("1 task(s)\nbuild ... not running\n", False),
    ("build ... running\n", False),
    (AGY_BG_FOOTER + "later output line\n" * 16 + AGY_DONE_FOOTER, False),
    ("", False),
])
def test_footer_background_running_cases(visible, expected):
    assert ow.footer_background_running(visible) is expected


def test_agy_background_task_waits_and_wakes_once_after_90_minutes(world):
    """m7-flowmute20a #2: coder4 (agy) shows agent_status='done' while its own background command runs
    ('1 task(s)' and '... running' in the footer). Not stalled for 15 polls; wakes once after 90 min
    (persisted across Watcher restarts), and resets once the pane works again."""
    sh, w, root, clock, *_ = world
    sh.tasks["mml-m7-rel20dry-r1"] = {"id": "mml-m7-rel20dry-r1", "state": "running", "role": "code",
                                     "lane": "lane4", "pane": "mml-coder4", "deps": []}
    w = ow.Watcher(sh, root=root, now=lambda: clock[0])
    sh.status["mml-coder4"] = "done"
    sh.visible["mml-coder4"] = AGY_BG_FOOTER
    t0 = clock[0]
    # 20 polls over 20 minutes: healthy wait, no STALLED wake
    for _ in range(20):
        assert w.poll() is None
        clock[0] += 60
    # 89 minutes total: still quiet
    clock[0] = t0 + 89 * 60
    assert w.poll() is None
    # 90 minutes: wakes ONCE
    clock[0] = t0 + 90 * 60
    text = w.poll()
    assert text is not None and text.startswith("STALLED ")
    assert "mml-m7-rel20dry-r1 on mml-coder4 is waiting on a background task for 90 min" in text
    assert "1 task(s)" in text
    # Next polls and after a Watcher restart (every wake restarts orch_wake.py): silent
    clock[0] += 60
    assert w.poll() is None
    w2 = ow.Watcher(sh, root=root, now=lambda: clock[0])
    clock[0] += 600
    assert w2.poll() is None
    # Pane works again, then later enters a new 90-minute wait: wakes once again
    sh.status["mml-coder4"] = "working"
    assert w2.poll() is None
    sh.status["mml-coder4"] = "done"
    sh.visible["mml-coder4"] = AGY_BG_FOOTER
    assert w2.poll() is None
    clock[0] += 90 * 60
    text2 = w2.poll()
    assert text2 is not None and "waiting on a background task for 90 min" in text2


def test_truly_done_agy_pane_still_stalls_at_15_polls(world):
    """m7-flowmute20a #2 planted opposite: a truly done and silent agy pane (or one with 0 task(s) / exited task)
    must still wake STALLED on poll 15, just as fast as before."""
    sh, w, root, clock, *_ = world
    sh.tasks["mml-m7-rel20dry-r1"] = {"id": "mml-m7-rel20dry-r1", "state": "running", "role": "code",
                                     "lane": "lane4", "pane": "mml-coder4", "deps": []}
    w = ow.Watcher(sh, root=root, now=lambda: clock[0])
    sh.status["mml-coder4"] = "done"
    sh.visible["mml-coder4"] = AGY_DONE_FOOTER
    assert all(w.poll() is None for _ in range(14))
    text = w.poll()
    assert text is not None and text.startswith("STALLED ")
    assert "mml-m7-rel20dry-r1 on mml-coder4 is done for 15 polls" in text

