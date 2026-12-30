"""tools/orch_automerge.py: one look at Servbot's ready lane tips: the oldest is merged with the merge command and closed, a failure is said,
an untitled tip and an open merge are left alone."""
import fcntl
import json
import subprocess
import sys
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
import orch_automerge as am  # noqa: E402


class Fake:
    def __init__(self, tips, rc=0, output="merged lane6 as abc1234\n", open_merge=False, mark=(True, ""), gate=None):
        self.tips, self.rc, self.output, self.open_merge, self.mark, self.gate = tips, rc, output, open_merge, mark, gate
        self.ran, self.marked = [], []

    untitled = None

    def load_untitled(self):
        return dict(self.untitled or {})

    def save_untitled(self, d):
        self.untitled = dict(d)

    def ready_tips(self, queue):
        return self.tips

    def merge(self, argv):
        self.ran.append(argv)
        return self.rc, self.output

    def mark_merged(self, tip, sha):
        self.marked.append((tip, sha))
        return self.mark

    def head(self):
        return "abc1234"

    # m7-sluser1: the push after a merge (off unless a test sets push_cfg)
    push_cfg = (False, "origin")
    branch_at = "abc1234" + "0" * 33
    push_rc, push_out = 0, "To origin\n=\trefs/heads/mml1-1.0:refs/heads/mml1-1.0\t[up to date]\nDone\n"
    pushes = None

    def push_config(self):
        if isinstance(self.push_cfg, Exception):
            raise self.push_cfg
        return self.push_cfg

    def branch_sha(self, branch):
        return self.branch_at

    def push(self, remote, branch):
        self.pushes = (self.pushes or []) + [(remote, branch)]
        return self.push_rc, self.push_out

    def merge_open(self):
        return self.open_merge

    def gate_running(self):
        return self.gate

    tree = "tree-1"                                           # m7-mergefail1: master's HEAD + status fingerprint

    def tree_state(self):
        return self.tree

    # m7-tiptest1: the NO VERDICT retest (no failed tips unless a test sets them)
    failed = None
    jobs = {}
    retests = None
    launch_fails = False

    def failed_tips(self, queue):
        return None if self.failed is None else json.loads(json.dumps(self.failed))   # a snapshot: later changes are not in it

    def job(self, job):
        return self.jobs.get(job)

    on_launch = None                                          # m7-orchharden1: called during a launch (someone edits the tip meanwhile)
    on_show = None                                            # called on each live `tip show`, before it answers

    def relaunch(self, queue, jtype, args):
        self.launched = getattr(self, "launched", []) + [(queue, jtype, dict(args))]
        if self.on_launch:
            self.on_launch(self)
        return (None, "servbot: refused") if self.launch_fails else (f"j{900 + len(self.launched)}", "")

    def tip(self, tip):
        if self.on_show:
            self.on_show(self)
        return next((dict(t) for t in [*(self.failed or []), *self.tips] if t["id"] == tip), None)

    edit_fails = 0                                            # this many `tip edit`s fail first
    edit_timeouts = 0                                         # this many `tip edit`s raise a subprocess timeout first (the edit lands)

    def set_job(self, tip, job):
        self.edits = getattr(self, "edits", []) + [(tip, job)]
        self.saved_at_edit = getattr(self, "saved_at_edit", []) + [json.loads(json.dumps(self.retests))]
        if self.edit_timeouts:
            self.edit_timeouts -= 1
            for t in self.failed or []:                       # the edit reached the database; only its reply was lost
                if t["id"] == tip:
                    t["job"] = job
            raise subprocess.TimeoutExpired(["servbot", "tip", "edit"], 60)
        if self.edit_fails:
            self.edit_fails -= 1
            return False, "servbot: database is locked"
        return True, ""

    held = None                                               # m7-orchtool2: the CHECK FAILED holds

    def load_held(self):
        return json.loads(json.dumps(self.held or {}))

    def save_held(self, d):
        self.held = json.loads(json.dumps(d))

    reruns = None                                             # m7-splatrc1: the reruns `--rerun` recorded

    def load_reruns(self):
        return json.loads(json.dumps(self.reruns or {}))

    def load_retests(self):
        return dict(self.retests or {})

    def save_retests(self, d):
        self.retests = json.loads(json.dumps(d))

    # m7-batchmerge1: batch mode (off here, so these tests keep the one-tip path; tests/test_orch_batchmerge.py turns it on)
    batch_cfg = (False, 4)
    batch_failed = None
    ancestors = ()                                            # (a, b) pairs: commit a is in b's history

    def batch_config(self):
        if isinstance(self.batch_cfg, Exception):
            raise self.batch_cfg
        return self.batch_cfg

    def load_batch_failed(self):
        return json.loads(json.dumps(self.batch_failed or {}))

    def save_batch_failed(self, d):
        self.batch_failed = json.loads(json.dumps(d))

    def is_ancestor(self, a, b):
        return (a, b) in self.ancestors


TIPS = [{"id": "t8", "lane": "decomp", "rev": "2" * 40, "title": "segroute96", "created": 20.0},
        {"id": "t7", "lane": "lane6", "rev": "1" * 40, "title": "pcplay61-62 (street 3's train)", "created": 10.0}]


def test_the_oldest_ready_tip_is_merged_and_closed():
    sh = Fake(TIPS)
    event, tail = am.step(sh, "mml", "bash .team/orch/mergetip.sh")
    assert event == f"AUTOMERGE merged lane6 {'1' * 40} (tip t7) as abc1234" and tail == ["merged lane6 as abc1234"]
    assert sh.ran == [["bash", ".team/orch/mergetip.sh", "lane6", "1" * 40, "pcplay61-62 (street 3's train)"]] and sh.marked == [("t7", "abc1234")]


def test_a_failed_merge_is_said_and_the_tip_stays_open():
    sh = Fake(TIPS, rc=1, output="x\n\nMERGE CONFLICT in lane6: docs/commands.md (merge left open for the orchestrator)\n")
    event, tail = am.step(sh, "mml", "bash m.sh")
    assert event == f"AUTOMERGE merge FAILED lane6 {'1' * 40} (tip t7): MERGE CONFLICT in lane6: docs/commands.md (merge left open for the orchestrator)"
    assert sh.marked == [] and tail[0] == "x"
    assert am.step(Fake(TIPS, rc=2, output=""), "mml", "bash m.sh")[0].endswith("(tip t7): exit 2")


def test_nothing_ready_an_open_merge_an_untitled_tip_a_dry_run_and_a_servbot_error():
    assert am.step(Fake([]), "mml", "m") is None and am.step(Fake(None), "mml", "m") is None
    sh = Fake(TIPS, open_merge=True)
    assert am.step(sh, "mml", "m") is None and sh.ran == []
    sh = Fake([dict(TIPS[1], title=" ")])
    assert am.step(sh, "mml", "m")[0] == "AUTOMERGE tip t7 (lane6 111111111) is ready but has no title: servbot tip edit t7 --title TEXT" and sh.ran == []
    sh = Fake(TIPS)
    assert am.step(sh, "mml", "bash m.sh", dry_run=True)[0].startswith(f"AUTOMERGE dry run: would merge lane6 {'1' * 40} (tip t7) with: bash m.sh lane6")
    assert sh.ran == [] and sh.marked == []
    sh = Fake(TIPS, mark=(False, "servbot: tip t7 is merged"))
    assert am.step(sh, "mml", "m")[0].endswith("as abc1234; but `servbot tip merged t7` failed: servbot: tip t7 is merged")


def test_a_running_gate_is_not_now_and_is_said_once_per_gate():
    sh, heard = Fake(TIPS, gate="127"), []
    assert am.step(sh, "mml", "m", say=heard.append) is None and am.step(sh, "mml", "m") is None
    assert sh.ran == [] and sh.marked == [] and heard == ["127"]
    sh.gate = None                                                               # the gate ended: the next look merges
    assert am.step(sh, "mml", "m")[0] == f"AUTOMERGE merged lane6 {'1' * 40} (tip t7) as abc1234" and len(sh.ran) == 1


class LockedShell(am.Shell):
    """The real gate-lock probe over a temporary tree; Servbot and the merge command are fakes."""
    ready_tips, merge, mark_merged, head = Fake.ready_tips, Fake.merge, Fake.mark_merged, Fake.head

    def __init__(self, root):
        super().__init__(root)
        self.tips, self.rc, self.output, self.mark, self.ran, self.marked = TIPS, 0, "ok\n", (True, ""), [], []

    def tip(self, tip):
        return next((dict(t) for t in self.tips if t["id"] == tip), None)


def test_the_real_gate_lock_held_means_no_merge_and_released_means_merge(tmp_path):
    (tmp_path / ".team/orch").mkdir(parents=True)
    sh = LockedShell(tmp_path)
    assert sh.gate_running() is None                                             # no lock file yet
    gate = open(tmp_path / ".team/orch/gate.lock", "w")
    gate.write("127 pid 1 started 2026-11-17 03:30\n")
    gate.flush()
    fcntl.flock(gate, fcntl.LOCK_EX)                                             # as gate.sh holds it
    heard = []
    assert am.step(sh, "mml", "m", say=heard.append) is None and sh.ran == [] and heard == ["127"]
    fcntl.flock(gate, fcntl.LOCK_UN)
    gate.close()
    assert am.step(sh, "mml", "m")[0].startswith("AUTOMERGE merged lane6") and len(sh.ran) == 1
    shared = open(tmp_path / ".team/orch/gate.lock")
    fcntl.flock(shared, fcntl.LOCK_SH)                                           # a mergetip.sh merge holds it shared: not a gate
    assert sh.gate_running() is None
    shared.close()


class RaceShell(Fake):
    """The probe sees no gate; a gate takes the lock before the merge command runs, so mergetip.sh refuses with exit 3 once."""

    def __init__(self):
        super().__init__(TIPS)
        self.refusals = 1

    def merge(self, argv):
        self.ran.append(argv)
        if self.refusals:
            self.refusals -= 1
            self.gate = "128"                                                   # the gate is running now
            return 3, "mergetip.sh: gate 128 is running (.team/orch/gate.lock); not merging lane6 " + "1" * 40 + "\n"
        return 0, "merged lane6 as abc1234\n"


def test_a_gate_that_wins_the_race_after_the_probe_is_not_now_and_the_next_poll_merges():
    sh, heard = RaceShell(), []
    assert am.step(sh, "mml", "m", say=heard.append) is None                     # no AUTOMERGE event, no am log, no failure
    assert heard == ["128"] and sh.marked == [] and len(sh.ran) == 1
    assert am.step(sh, "mml", "m", say=heard.append) is None and len(sh.ran) == 1  # the gate still runs: the probe holds the tip back
    sh.gate = None                                                               # the gate ended: the tip, still ready, is retried
    assert am.step(sh, "mml", "m", say=heard.append)[0] == f"AUTOMERGE merged lane6 {'1' * 40} (tip t7) as abc1234"
    assert len(sh.ran) == 2 and sh.marked == [("t7", "abc1234")]


def test_main_keeps_polling_after_a_gate_refusal(monkeypatch, tmp_path, capsys):
    sh = RaceShell()
    sh.gate = None
    calls = []

    def fake_merge(argv):
        calls.append(argv)
        if len(calls) == 1:
            return 3, "mergetip.sh: gate 128 is running (.team/orch/gate.lock); not merging\n"
        return 0, "ok\n"
    sh.merge = fake_merge
    monkeypatch.setattr(am, "ROOT", tmp_path)
    monkeypatch.setattr(am, "Shell", lambda: sh)
    monkeypatch.setattr(am.time, "sleep", lambda s: None)
    assert am.main(["--poll", "1"]) == 0 and len(calls) == 2
    out = capsys.readouterr().out
    assert "waiting for gate 128" in out and "FAILED" not in out and "AUTOMERGE merged lane6" in out
    logs = list((tmp_path / ".team/orch").glob("am-*.log"))
    assert len(logs) == 1 and "FAILED" not in logs[0].read_text()


# --- m7-tiptest1: a NO VERDICT tip test is launched again (RETESTS times), then said once ----------------------------------------------------

NV = "farmtest 1111111111: NO VERDICT: pc-farm-build: queued 14400 s (job x never started before the 14400 s deadline) (exit 3) (logs: /w)"
FAILED_TIP = {"id": "t9", "lane": "swfix", "rev": "1" * 40, "title": "x", "created": 5.0, "job": "j100", "test": "failed", "test_result": NV}
JOB = {"id": "j100", "state": "failed", "handle": {"type": "farmtest", "args": {"rev": "1" * 40, "steps": "pc-check,pc-test-farm"}}}


def nv_shell(**kw):
    sh = Fake([], **kw)
    sh.failed, sh.jobs = [dict(FAILED_TIP)], {"j100": JOB}
    return sh


def test_a_no_verdict_tip_test_is_launched_again_with_the_same_arguments():
    sh, said = nv_shell(), []
    assert am.retest(sh, "mml", say=said.append) is None                          # no event: nobody wakes
    assert sh.launched == [("mml", "farmtest", {"rev": "1" * 40, "steps": "pc-check,pc-test-farm"})] and sh.edits == [("t9", "j901")]
    assert sh.retests == {"t9": {"jobs": ["j901"], "said": False}}
    assert len(said) == 1 and said[0].startswith("orch_automerge: retest tip t9 (swfix 111111111) test j100: NO VERDICT (") and "(1/3)" in said[0]


def test_after_the_retests_the_next_no_verdict_is_one_event():
    sh = nv_shell()
    sh.retests = {"t9": {"jobs": ["j1", "j2", "j3"], "said": False}}
    ev = am.retest(sh, "mml", say=lambda m: None)
    assert ev.startswith("AUTOMERGE tip t9 (swfix 111111111) test j100: NO VERDICT 4 times, not tested again: farmtest")
    assert not getattr(sh, "launched", []) and sh.retests["t9"]["said"] is True
    assert am.retest(sh, "mml", say=lambda m: None) is None                     # said once


def test_a_real_failure_and_a_foreign_revision_are_never_retested():
    sh = nv_shell()
    sh.failed[0]["test_result"] = "farmtest 1111111111 exit 1: FAIL (pc-test-farm, exit 2), log: x"
    assert am.retest(sh, "mml", say=lambda m: None) is None and not getattr(sh, "launched", [])
    sh, said = nv_shell(), []
    sh.jobs = {"j100": {"handle": {"type": "farmtest", "args": {"rev": "2" * 40}}}}
    assert am.retest(sh, "mml", say=said.append) is None and not getattr(sh, "launched", []) and "another revision" in said[0]


def test_a_failed_launch_is_said_and_tried_again_next_poll():
    sh, said = nv_shell(), []
    sh.launch_fails = True
    assert am.retest(sh, "mml", say=said.append) is None and "the retest launch failed" in said[0]
    assert sh.retests == {"t9": {"jobs": [], "said": False}}                    # nothing counted


def test_an_unattached_replacement_is_pending_and_counted_only_once_the_retry_attaches_it():
    sh, said = nv_shell(), []
    sh.edit_fails = 2                                         # the first attachment and its first retry fail
    am.retest(sh, "mml", say=said.append)
    assert sh.retests == {"t9": {"jobs": [], "pending": {"job": "j901", "src": "j100", "rev": "1" * 40}, "said": False}} and "kept as pending" in said[-1]
    am.retest(sh, "mml", say=said.append)                    # the tip is still on j100: attach again, launch nothing
    assert len(sh.launched) == 1 and sh.retests["t9"]["pending"] == {"job": "j901", "src": "j100", "rev": "1" * 40} and "failed again" in said[-1]
    am.retest(sh, "mml", say=said.append)                    # the retry is accepted: counted now, once
    assert len(sh.launched) == 1 and sh.edits == [("t9", "j901")] * 3
    assert sh.retests == {"t9": {"jobs": ["j901"], "said": False}} and "attached the pending retest j901 (1/3)" in said[-1]
    sh.edit_fails = 99                                        # every later attachment fails: three polls launch one job only
    for _ in range(3):
        assert am.retest(sh, "mml", say=said.append) is None
    assert len(sh.launched) == 2 and sh.retests["t9"] == {"jobs": ["j901"], "pending": {"job": "j902", "src": "j100", "rev": "1" * 40},
                                                          "said": False}


def test_a_pending_replacement_found_attached_is_counted_then_judged():
    sh = nv_shell()
    sh.retests = {"t9": {"jobs": ["j1", "j2"], "pending": "j100", "said": False}}
    ev = am.retest(sh, "mml", say=lambda m: None)             # j100 is the pending one, attached and ended: 3/3, so the event
    assert ev.startswith("AUTOMERGE tip t9 (swfix 111111111) test j100: NO VERDICT 4 times")
    assert sh.retests["t9"] == {"jobs": ["j1", "j2", "j100"], "said": True} and not getattr(sh, "launched", [])


def test_the_pending_retest_is_saved_before_the_edit_and_a_timed_out_edit_is_attached_next_poll():
    sh, said = nv_shell(), []
    sh.edit_timeouts = 1                                      # the edit lands, its reply times out
    assert am.retest(sh, "mml", say=said.append) is None      # the timeout never escapes the polling loop
    assert sh.saved_at_edit[0] == {"t9": {"jobs": [], "pending": {"job": "j901", "src": "j100", "rev": "1" * 40}, "said": False}}
    assert "kept as pending" in said[-1] and "TimeoutExpired" in said[-1]
    sh.failed[0]["job"] = "j100"                              # a lost edit: the tip still names j100, so the next poll attaches j901
    assert am.retest(sh, "mml", say=said.append) is None
    assert len(sh.launched) == 1 and sh.edits == [("t9", "j901")] * 2 and sh.retests["t9"] == {"jobs": ["j901"], "said": False}
    sh = nv_shell()
    sh.edit_timeouts = 2                                      # the retry's reply times out too: still pending, nothing launched
    am.retest(sh, "mml", say=lambda m: None)
    sh.failed[0]["job"] = "j100"
    am.retest(sh, "mml", say=said.append)
    assert len(sh.launched) == 1 and "failed again" in said[-1] and sh.retests["t9"]["pending"]["job"] == "j901"
    am.retest(sh, "mml", say=said.append)                    # the retry's edit landed (the tip names j901, NO VERDICT): counted, no edit
    assert sh.retests["t9"]["jobs"] == ["j901"] and "pending" not in sh.retests["t9"] and len(sh.edits) == 2


def test_a_pending_retest_is_dropped_once_the_tip_names_another_job_or_revision():
    sh, said = nv_shell(), []
    sh.retests = {"t9": {"jobs": [], "pending": {"job": "j777", "src": "j100", "rev": "1" * 40}, "said": False}}
    sh.failed[0]["job"], sh.jobs = "j850", {"j850": dict(JOB, id="j850")}   # someone pointed the tip at j850 (NO VERDICT too)
    am.retest(sh, "mml", say=said.append)
    assert "dropped" in said[0] and sh.edits == [("t9", "j901")]             # never edited back to j777; j850 is retested afresh
    assert sh.retests["t9"] == {"jobs": ["j901"], "said": False}
    sh, said = nv_shell(), []                                 # the same job id but another revision: superseded as well
    sh.retests = {"t9": {"jobs": [], "pending": {"job": "j777", "src": "j100", "rev": "2" * 40}, "said": False}}
    am.retest(sh, "mml", say=said.append)
    assert "dropped" in said[0] and ("t9", "j777") not in sh.edits


def test_a_legacy_bare_pending_id_is_counted_only_when_the_tip_names_it_at_its_revision_else_dropped():
    # m7-orchharden1 (tiptest1fix2 review #2): an old bare id has no source job, so it is never attached over the tip's own job
    sh, said = nv_shell(), []
    sh.retests = {"t9": {"jobs": [], "pending": "j777", "said": False}}
    sh.failed[0]["job"], sh.jobs = "j850", {"j850": dict(JOB, id="j850")}   # j777 was pending from j100; the tip now names j850
    am.retest(sh, "mml", say=said.append)
    assert "the old pending retest j777 names no source job" in said[0] and ("t9", "j777") not in sh.edits
    assert sh.edits == [("t9", "j901")] and sh.retests["t9"] == {"jobs": ["j901"], "said": False}   # j850 judged afresh
    sh, said = nv_shell(), []                                 # the tip names j777, but j777 tested another revision: dropped too
    sh.retests = {"t9": {"jobs": [], "pending": "j777", "said": False}}
    sh.failed[0]["job"], sh.jobs = "j777", {"j777": {"handle": {"type": "farmtest", "args": {"rev": "2" * 40}}}}
    am.retest(sh, "mml", say=said.append)
    assert "dropped" in said[0] and sh.retests["t9"]["jobs"] == [] and "another revision" in said[-1]
    sh = nv_shell()                                           # the tip names it and it tested this revision: counted, nothing edited
    sh.retests = {"t9": {"jobs": [], "pending": "j777", "said": False}}
    sh.failed[0]["job"], sh.jobs = "j777", {"j777": dict(JOB, id="j777")}
    am.retest(sh, "mml", say=lambda m: None)
    assert sh.retests["t9"]["jobs"][0] == "j777" and ("t9", "j777") not in getattr(sh, "edits", [])


def test_the_attachment_rereads_the_live_tip_and_never_overwrites_a_tip_moved_after_the_snapshot():
    # m7-orchharden1 (tiptest1fix2 review #1): the first edit, after the launch, sees a tip moved to j850 during the launch
    sh, said = nv_shell(), []

    def move(s, job="j850", rev=None):
        s.failed[0]["job"] = job
        if rev:
            s.failed[0]["rev"] = rev
    sh.on_launch = move
    assert am.retest(sh, "mml", say=said.append) is None
    assert not getattr(sh, "edits", []) and sh.retests["t9"] == {"jobs": [], "said": False}
    assert "launched j901, but the tip now names j850 at 111111111: not attached, dropped" in said[-1]
    sh, said = nv_shell(), []                                 # the same during the launch, but the revision moved
    sh.on_launch = lambda s: move(s, "j100", "3" * 40)
    am.retest(sh, "mml", say=said.append)
    assert not getattr(sh, "edits", []) and "333333333: not attached" in said[-1] and "pending" not in sh.retests["t9"]
    # a later attachment: the poll's snapshot still names j100, the tip moves after it and before the edit
    sh, said = nv_shell(), []
    sh.retests = {"t9": {"jobs": [], "pending": {"job": "j777", "src": "j100", "rev": "1" * 40}, "said": False}}
    sh.on_show = move
    am.retest(sh, "mml", say=said.append)
    assert not getattr(sh, "edits", []) and not getattr(sh, "launched", [])
    assert sh.retests["t9"] == {"jobs": [], "said": False} and "j777 was not attached: the tip now names j850" in said[-1]
    sh.on_show = None                                         # the next poll judges j850, the tip's own job, afresh
    sh.jobs = {"j850": dict(JOB, id="j850")}
    am.retest(sh, "mml", say=said.append)
    assert sh.edits == [("t9", "j901")] and sh.retests["t9"] == {"jobs": ["j901"], "said": False}
    sh = nv_shell()                                           # an unanswered `tip show`: a failure, kept pending, no edit, no launch
    sh.retests = {"t9": {"jobs": [], "pending": {"job": "j777", "src": "j100", "rev": "1" * 40}, "said": False}}
    sh.tip = lambda tip: None
    am.retest(sh, "mml", say=lambda m: None)
    assert not getattr(sh, "edits", []) and sh.retests["t9"]["pending"]["job"] == "j777" and not getattr(sh, "launched", [])


def test_dry_run_launches_nothing():
    sh, said = nv_shell(), []
    assert am.retest(sh, "mml", dry_run=True, say=said.append) is None and not getattr(sh, "launched", []) and sh.retests is None
    assert "would retest tip t9" in said[0]


def test_retest_due_and_the_state_file(tmp_path):
    tip = dict(FAILED_TIP)
    assert am.retest_due(tip, {}) and am.retest_due(tip, {"t9": {"jobs": ["a", "b"]}}) and not am.retest_due(tip, {"t9": {"jobs": ["a", "b", "c"]}})
    assert not am.retest_due(dict(tip, test_result="farmtest x exit 1: FAIL (y)"), {}) and not am.retest_due(dict(tip, test="passed"), {})
    assert am.load_retests(tmp_path) == {}
    am.save_retests({"t9": {"jobs": ["j1"], "said": False}}, tmp_path)
    assert am.load_retests(tmp_path) == {"t9": {"jobs": ["j1"], "said": False}}
    (tmp_path / am.RETESTS_FILE).write_text("{bad")
    assert am.load_retests(tmp_path) == {}


# --- m7-orchtool2: one CHECK FAILED per revision -----------------------------------------------------------------------------------
CF = ("CHECK FAILED (pytest: tests/test_ps1_macro_identity.py::test_the_pairs_are_unique_and_cover_every_link_macro ) in decomp "
      "(merge aborted, nothing committed; the tip stays open; see .team/orch/mergetip.log)\n")
T243 = {"id": "t243", "lane": "decomp", "rev": "4" * 40, "title": "x", "created": 1.0}


def test_a_check_failed_tip_is_not_merged_again_until_its_revision_changes():
    """t243 2026-11-22: retried four times in six hours at one revision, the same CHECK FAILED test each time (one wake each)."""
    sh, notes = Fake([dict(T243)], rc=1, output=CF), []
    event, _ = am.step(sh, "mml", "m", note=notes.append)
    assert event.startswith(f"AUTOMERGE merge FAILED decomp {'4' * 40} (tip t243): CHECK FAILED") and len(sh.ran) == 1
    h = sh.held["t243"]
    assert (h["rev"], h["said"], h["lane"], h["why"]) == ("4" * 40, False, "decomp", CF.strip()) and h["since"] > 0
    for _ in range(3):                                            # later polls: no merge, no event, said once on stdout
        assert am.step(sh, "mml", "m", note=notes.append) is None
    assert len(sh.ran) == 1 and len(notes) == 1 and "t243" in notes[0] and "held" in notes[0]
    sh.tips = [dict(T243), dict(TIPS[0])]                         # another ready tip still merges meanwhile
    sh.rc, sh.output = 0, "ok\n"
    assert am.step(sh, "mml", "m")[0] == f"AUTOMERGE merged decomp {'2' * 40} (tip t8) as abc1234"
    sh.tips = [dict(T243, rev="5" * 40)]                          # a new revision: merged again, the hold dropped
    assert am.step(sh, "mml", "m")[0] == f"AUTOMERGE merged decomp {'5' * 40} (tip t243) as abc1234"
    assert sh.held == {} and len(sh.ran) == 3


def test_splatrc1_without_rerun_a_cleared_hold_reruns_the_same_merge_command():
    """Old behaviour, kept: deleting the hold by hand merges again with the same command (mjs_job.py then hands back MJS's cached
    failed job for an unchanged merge sha, so the tip is held again)."""
    sh = Fake([dict(T243)], rc=1, output=CF)
    am.step(sh, "mml", "m")
    sh.held = {}
    am.step(sh, "mml", "m")
    assert sh.ran[0] == sh.ran[1] == ["m", "decomp", "4" * 40, "x"] and "t243" in sh.held


def test_splatrc1_rerun_drops_the_hold_and_merges_with_a_rerun_count(tmp_path, capsys):
    """`--rerun t243` records rerun 1 at the held revision; the next poll drops the hold and runs the merge under MML_ORCH_MJS_RERUN=1;
    a poll after an interrupted merge uses 1 again (mjs_job.py reattaches); a second failure holds it with rerun 1 until --rerun asks 2."""
    sh, notes = Fake([dict(T243)], rc=1, output=CF_JOB), []
    sh.load_reruns = lambda: am.load_reruns(tmp_path)
    am.step(sh, "mml", "m")
    held = tmp_path / am.HELD_FILE
    held.parent.mkdir(parents=True)
    held.write_text(json.dumps(sh.held))
    ended = lambda job, key: ("ended", "MJS x failed")    # noqa: E731  (m7-splatrc1fix1: a fresh key needs the held job ended)
    assert am.request_rerun("t8", tmp_path, job_state=ended) == 2          # not held: nothing to rerun
    assert am.request_rerun("t243", tmp_path, job_state=ended) == 0
    assert "rerun 1 requested" in capsys.readouterr().out
    sh.rc, sh.output = 3, "mergetip.sh: another mergetip.sh is running (.team/orch/mergetip.lock); not merging\n"
    assert am.step(sh, "mml", "m", note=notes.append) is None                                          # interrupted: not now
    assert "t243" not in sh.held and "rerun 1 requested; hold dropped" in notes[0]
    sh.rc, sh.output = 1, CF_JOB
    assert am.step(sh, "mml", "m")[0].startswith("AUTOMERGE merge FAILED")
    assert sh.ran[1] == sh.ran[2] == ["env", "MML_ORCH_MJS_RERUN=1", "m", "decomp", "4" * 40, "x"]
    assert sh.held["t243"]["rerun"] == 1
    assert am.step(sh, "mml", "m") is None and len(sh.ran) == 3                                       # held again: rerun 1 is spent
    held.write_text(json.dumps(sh.held))
    assert am.request_rerun("t243", tmp_path, job_state=ended) == 0
    sh.rc, sh.output = 0, "ok\n"
    assert am.step(sh, "mml", "m")[0].startswith("AUTOMERGE merged decomp")
    assert sh.ran[-1][:2] == ["env", "MML_ORCH_MJS_RERUN=2"] and sh.held == {}
    sh.tips = [dict(T243, rev="5" * 40)]                                                               # a new revision: no rerun count
    am.step(sh, "mml", "m")
    assert sh.ran[-1] == ["m", "decomp", "5" * 40, "x"]


HELD_JOB = "261208-120000-abc123"
CF_JOB = (f"CHECK FAILED (MJS: wait ended while job was active; reattach using the same key) in decomp (nothing merged; MJS {HELD_JOB} "
          f"key mml-merge-decomp-{'7' * 12}; see .team/orch/mergetip.log)\n")


def held_rerun_walk(tmp_path, output, job_state):
    """A merge whose output is OUTPUT is held; `--rerun t243` (with JOB_STATE) is recorded; the next poll's merge command."""
    sh, notes = Fake([dict(T243)], rc=1, output=output), []
    sh.load_reruns = lambda: am.load_reruns(tmp_path)
    am.step(sh, "mml", "m")
    held = tmp_path / am.HELD_FILE
    held.parent.mkdir(parents=True, exist_ok=True)
    held.write_text(json.dumps(sh.held))
    asked = []
    assert am.request_rerun("t243", tmp_path, job_state=lambda job, key: asked.append((job, key)) or job_state) == 0
    sh.rc, sh.output = 0, "ok\n"
    assert am.step(sh, "mml", "m", note=notes.append)[0].startswith("AUTOMERGE merged decomp")   # the hold was dropped
    return sh, asked, notes


@pytest.mark.parametrize("state", ["active", "unknown"])
def test_splatrc1fix1_a_rerun_of_a_live_or_unconfirmed_job_keeps_its_key(tmp_path, capsys, state):
    """m7-splatrc1fix1 (review P2): the hold keeps the job and key of its CHECK FAILED line; while MJS does not confirm that job ended
    (queued/running, or unknown: fail closed), `--rerun` drops the hold but allocates no new key, so the next poll reattaches."""
    sh, asked, notes = held_rerun_walk(tmp_path, CF_JOB, (state, f"MJS {HELD_JOB} queued"))
    assert asked == [(HELD_JOB, f"mml-merge-decomp-{'7' * 12}")]
    out = capsys.readouterr().out
    assert f"its job is {state}" in out and "no new key" in out and "rerun 1" not in out
    assert sh.ran[1] == sh.ran[0] == ["m", "decomp", "4" * 40, "x"]                 # no MML_ORCH_MJS_RERUN: the original key
    assert "same key: reattach" in notes[0]
    r = am.load_reruns(tmp_path)["t243"]
    assert r["count"] == 0 and r["asks"] == 1


def test_splatrc1fix1_a_hold_without_a_job_is_unknown_and_keeps_the_key(tmp_path, capsys):
    """An older CHECK FAILED line names no job: MJS cannot be asked, so no new key (fail closed)."""
    sh, asked, _ = held_rerun_walk(tmp_path, CF, ("ended", "never asked"))
    assert asked == [] and "job" not in json.loads((tmp_path / am.HELD_FILE).read_text())["t243"]
    assert "its job is unknown (the hold names no MJS job)" in capsys.readouterr().out
    assert sh.ran[1] == sh.ran[0] == ["m", "decomp", "4" * 40, "x"]
    assert am.mjs_job_state(None) == ("unknown", "the hold names no MJS job")


def test_splatrc1fix1_a_rerun_of_an_ended_job_gets_the_fresh_key(tmp_path, capsys):
    sh, asked, _ = held_rerun_walk(tmp_path, CF_JOB, ("ended", f"MJS {HELD_JOB} failed"))
    assert asked == [(HELD_JOB, f"mml-merge-decomp-{'7' * 12}")]
    assert "rerun 1 requested" in capsys.readouterr().out
    assert sh.ran[1] == ["env", "MML_ORCH_MJS_RERUN=1", "m", "decomp", "4" * 40, "x"]


@pytest.mark.parametrize("rc, stdout, want", [
    (0, json.dumps({"id": HELD_JOB, "key": "k", "state": "failed", "exit": 1}), "ended"),
    (0, json.dumps({"id": HELD_JOB, "key": "k", "state": "cancelled"}), "ended"),
    (0, json.dumps({"id": HELD_JOB, "key": "k", "state": "done", "exit": 0}), "ended"),
    (0, json.dumps({"id": HELD_JOB, "key": "k", "state": "queued"}), "active"),
    (0, json.dumps({"id": HELD_JOB, "key": "k", "state": "running", "active": True}), "active"),
    (0, json.dumps({"id": HELD_JOB, "key": "k", "state": "failed", "active": True}), "active"),
    (0, json.dumps({"id": HELD_JOB, "key": "other", "state": "failed"}), "unknown"),            # another key
    (0, json.dumps({"id": "261208-000000-ffffff", "key": "k", "state": "failed"}), "unknown"),
    (0, "null", "unknown"),                                                                # pruned
    (0, json.dumps({"id": HELD_JOB, "key": "k", "state": "weird"}), "unknown"),
    (1, "", "unknown"),                                                                    # MJS did not answer
    (0, "not json", "unknown"),
])
def test_splatrc1fix1_only_a_confirmed_ended_job_counts_as_ended(monkeypatch, rc, stdout, want):
    calls = []
    monkeypatch.setattr(am.subprocess, "run", lambda argv, **kw: calls.append(argv) or subprocess.CompletedProcess(argv, rc, stdout, ""))
    assert am.mjs_job_state(HELD_JOB, "k")[0] == want
    assert calls == [["mjs", "status", HELD_JOB, "--json"]]


def test_splatrc1fix1_mjs_unreachable_is_unknown(monkeypatch):
    def boom(argv, **kw):
        raise subprocess.TimeoutExpired(argv, 60)
    monkeypatch.setattr(am.subprocess, "run", boom)
    assert am.mjs_job_state(HELD_JOB, "k")[0] == "unknown"


def test_splatrc1_rerun_refuses_a_merge_refused_hold(tmp_path, capsys):
    held = tmp_path / am.HELD_FILE
    held.parent.mkdir(parents=True)
    held.write_text(json.dumps({"t243": {"rev": "4" * 40, "said": True, "tree": "abc"}}))
    assert am.request_rerun("t243", tmp_path) == 2 and "MERGE REFUSED" in capsys.readouterr().out
    assert not (tmp_path / am.RERUNS_FILE).exists()


DEMOTED = ("demotecheck: tip t243 (decomp) tasks mml-m7-x-r1\n"
           "DEMOTED st05:func_80112345 MATCHING -> FUNCTIONAL\n"
           "demotecheck: 1 demotion(s), 1 not named, 0 promotion(s) (aaaa..bbbb, 1 unit file(s) read): st05:func_80112345\n"
           "CHECK FAILED (demotions no brief names: st05:func_80112345) in decomp (nothing merged; tools/demotecheck.py; see x)\n")


def test_m7_demtrip1_an_unnamed_demotion_holds_the_tip_with_the_list_as_its_reason():
    """mergetip.sh's demotion tripwire ends in a CHECK FAILED line: the tip is held at its revision, the functions in the reason."""
    sh, notes = Fake([dict(T243)], rc=1, output=DEMOTED), []
    event, _ = am.step(sh, "mml", "m", note=notes.append)
    assert "CHECK FAILED (demotions no brief names: st05:func_80112345)" in event
    assert sh.held["t243"]["why"].startswith("CHECK FAILED (demotions no brief names: st05:func_80112345)")
    assert am.step(sh, "mml", "m", note=notes.append) is None and len(sh.ran) == 1
    assert len(notes) == 1 and "st05:func_80112345" in notes[0]


def test_a_conflict_or_a_dry_run_holds_nothing():
    sh = Fake([dict(T243)], rc=1, output="MERGE CONFLICT in decomp: docs/x.md (merge left open for the orchestrator)\n")
    assert "MERGE CONFLICT" in am.step(sh, "mml", "m")[0] and not sh.held
    assert "MERGE CONFLICT" in am.step(sh, "mml", "m")[0] and len(sh.ran) == 2


REFUSED = ("error: Your local changes to the following files would be overwritten by merge:\n\tconfig/servbot.yaml\n"
           "Aborting\nMERGE REFUSED (git: error: Your local changes to the following files would be overwritten by merge: "
           "config/servbot.yaml Please commit your changes or stash them before you merge. Aborting Merge with strategy ort failed.) "
           "in decomp (nothing touched; the tip stays open; see x)\n")


def test_mergefail1_a_refused_merge_is_reported_and_held_until_the_tree_or_revision_changes():
    """mergetip.sh's MERGE REFUSED line: one merge FAILED event naming it (the wake), the tip held with the line as its reason like a
    CHECK FAILED one; later polls on the same tree pass it over (said once); a changed master tree (cleaned by the orchestrator) or a new
    revision merges it again. Failing control at BASE: the hold was CHECK FAILED only, so every poll merged and woke again."""
    sh, notes = Fake([dict(T243)], rc=1, output=REFUSED), []
    event, _ = am.step(sh, "mml", "m", note=notes.append)
    assert event.startswith(f"AUTOMERGE merge FAILED decomp {'4' * 40} (tip t243): MERGE REFUSED (git: error: Your local changes")
    h = sh.held["t243"]
    assert (h["rev"], h["said"], h["lane"], h["tree"]) == ("4" * 40, False, "decomp", "tree-1")
    assert h["why"] == REFUSED.splitlines()[-1] and h["since"] > 0
    for _ in range(3):
        assert am.step(sh, "mml", "m", note=notes.append) is None
    assert len(sh.ran) == 1 and len(notes) == 1 and "git refused" in notes[0] and "MERGE REFUSED" in notes[0]
    sh.tree, sh.rc, sh.output = "tree-2", 0, "ok\n"                # the orchestrator cleaned master's tree: retried, merged
    assert am.step(sh, "mml", "m")[0] == f"AUTOMERGE merged decomp {'4' * 40} (tip t243) as abc1234"
    assert sh.held == {} and len(sh.ran) == 2
    sh.rc, sh.output = 1, REFUSED                                     # refused again, then a new revision of the tip: merged again
    am.step(sh, "mml", "m")
    sh.tips, sh.rc, sh.output = [dict(T243, rev="5" * 40)], 0, "ok\n"
    assert am.step(sh, "mml", "m")[0] == f"AUTOMERGE merged decomp {'5' * 40} (tip t243) as abc1234" and sh.held == {}


def test_mergefail1_an_unreadable_tree_never_holds_a_refusal_for_good():
    """tree_state() None (git failed) at the refusal or at a later poll: the hold ends at the next poll (retried, one wake per try)."""
    sh = Fake([dict(T243)], rc=1, output=REFUSED)
    sh.tree = None
    am.step(sh, "mml", "m")
    assert sh.held["t243"]["tree"] is None
    am.step(sh, "mml", "m")
    assert len(sh.ran) == 2


def test_mergefail1_shell_tree_state_follows_head_and_the_worktree(tmp_path):
    def g(*a):
        subprocess.run(["git", *a], cwd=tmp_path, check=True, capture_output=True)
    g("init", "-q", "-b", "master")
    g("config", "user.name", "t")
    g("config", "user.email", "t@example.invalid")
    (tmp_path / "a.txt").write_text("1\n")
    g("add", "a.txt")
    g("commit", "-qm", "1")
    sh = am.Shell(tmp_path)
    s1 = sh.tree_state()
    assert s1 and sh.tree_state() == s1
    (tmp_path / "a.txt").write_text("dirty\n")
    s2 = sh.tree_state()
    assert s2 != s1
    (tmp_path / "a.txt").write_text("1\n")
    assert sh.tree_state() == s1
    (tmp_path / "new.txt").write_text("u\n")                           # an untracked file can refuse a merge too
    assert sh.tree_state() != s1
    assert am.Shell(tmp_path / "missing").tree_state() is None


def test_main_wakes_once_for_a_check_failed_revision(monkeypatch, tmp_path, capsys):
    """Over three runs of the service (each event ends a run; systemd starts the next), one am log for t243's revision."""
    monkeypatch.setattr(am, "ROOT", tmp_path)
    monkeypatch.setattr(am.time, "sleep", lambda s: None)
    calls = []

    class Real(am.Shell):
        def ready_tips(self, queue):
            return [dict(T243)]

        def failed_tips(self, queue):
            return []

        def tip(self, tip):
            return dict(T243) if tip == T243["id"] else None

        def merge(self, argv):
            calls.append(argv)
            return 1, CF
    monkeypatch.setattr(am, "Shell", lambda: Real(tmp_path))
    assert am.main(["--once"]) == 0
    assert am.main(["--once"]) == 3 and am.main(["--once"]) == 3
    assert len(calls) == 1 and len(list((tmp_path / ".team/orch").glob("am-*.log"))) == 1
    out = capsys.readouterr().out
    assert out.count("is held") == 1, out
    h = json.loads((tmp_path / am.HELD_FILE).read_text())["t243"]
    assert (h["rev"], h["said"], h["why"]) == ("4" * 40, True, CF.strip())


def test_harden2_row3_3_a_dry_run_persists_no_hold_change():
    """Carried row 3 #3 (m7-orchtool2 review P2 #3): step(..., dry_run=True) saved the held map (a stale hold dropped, a current one
    marked said) without the service lock, so it could overwrite a CHECK FAILED hold the running service recorded meanwhile."""
    held = {"t243": {"rev": "4" * 40, "said": False}, "t9": {"rev": "9" * 40, "said": True}}
    sh, notes, saves = Fake([dict(T243), dict(T243, id="t9", rev="8" * 40, created=2.0)]), [], []
    sh.held = json.loads(json.dumps(held))
    real_save = sh.save_held
    sh.save_held = lambda d: (saves.append(d), real_save(d))
    event, _ = am.step(sh, "mml", "m", dry_run=True, note=notes.append)
    assert event.startswith(f"AUTOMERGE dry run: would merge decomp {'8' * 40} (tip t9)"), event
    assert saves == [] and sh.held == held and not sh.ran, (saves, sh.held)
    assert len(notes) == 1 and "t243" in notes[0]
    assert am.step(sh, "mml", "m", note=notes.append)[0].startswith("AUTOMERGE merged decomp")   # the service still saves
    assert sh.held == {"t243": {"rev": "4" * 40, "said": True}}


# --- m7-mergeguard1: mergetip.sh's other exit 3 (another mergetip.sh runs, or a merge opened after the probe) is not now too ----------------

@pytest.mark.parametrize("line,why", [
    ("mergetip.sh: another mergetip.sh is running (.team/orch/mergetip.lock); not merging lane6 " + "1" * 40, "another mergetip.sh is running"),
    ("mergetip.sh: a merge is open (MERGE_HEAD abc1234); finish or abort it first; not merging lane6 " + "1" * 40, "a merge is open"),
])
def test_mergeguard1_a_busy_refusal_is_not_now_and_never_a_gate_or_a_failure(line, why):
    sh = RaceShell()
    sh.gate = None
    sh.merge = lambda argv: (sh.ran.append(argv), (3, line + "\n"))[1]
    heard, busy = [], []
    assert am.step(sh, "mml", "m", say=heard.append, busy=busy.append) is None   # no event, no am log, the tip stays ready
    assert busy == [why] and heard == [] and sh.marked == []


def test_mergeguard1_main_says_a_busy_refusal_once_and_merges_when_free(monkeypatch, tmp_path, capsys):
    sh = RaceShell()
    sh.gate = None
    calls = []

    def fake_merge(argv):
        calls.append(argv)
        if len(calls) <= 2:
            return 3, "mergetip.sh: another mergetip.sh is running (.team/orch/mergetip.lock); not merging\n"
        return 0, "ok\n"
    sh.merge = fake_merge
    monkeypatch.setattr(am, "ROOT", tmp_path)
    monkeypatch.setattr(am, "Shell", lambda: sh)
    monkeypatch.setattr(am.time, "sleep", lambda s: None)
    assert am.main(["--poll", "1"]) == 0 and len(calls) == 3
    out = capsys.readouterr().out
    assert out.count("orch_automerge: mergetip.sh refused: another mergetip.sh is running") == 1
    assert "waiting for gate" not in out and "FAILED" not in out and "AUTOMERGE merged lane6" in out


def test_repeat_untitled_poll_skips_live_tip_show():
    """A synthetic Shell must read the live tip only when it may emit a new event."""
    sh = Fake([dict(TIPS[1], title='')])
    calls = []
    sh.on_show = lambda shell: calls.append(shell.tips[0]['id'])
    assert 'has no title' in am.step(sh, 'mml', 'm')[0]
    assert calls == ['t7']
    assert am.step(sh, 'mml', 'm') is None
    assert calls == ['t7']
    sh.tips[0]['rev'] = '3' * 40
    assert 'has no title' in am.step(sh, 'mml', 'm')[0]
    assert calls == ['t7', 't7']


def test_already_contained_tip_uses_normal_marking_and_reports_a_mark_failure():
    output = f"tip {'1' * 40} already in master at abc1234: no checks\n"
    sh = Fake(TIPS, output=output)
    assert am.step(sh, "mml", "m")[0] == "AUTOMERGE tip t7 already in master at abc1234: marked merged, no checks"
    assert sh.marked == [("t7", "abc1234")]
    sh = Fake(TIPS, output=output, mark=(False, "database locked"))
    event, _ = am.step(sh, "mml", "m")
    assert "marked merged, no checks" not in event
    assert event.endswith("but `servbot tip merged t7` failed: database locked")


@pytest.mark.parametrize("stored", ["abcdef1234", "ABCDEF1234", "abcdef1234" + "0" * 30])
@pytest.mark.parametrize("mark_ok", [True, False])
def test_recipewire1_contained_short_uppercase_and_mark_failure(stored, mark_ok):
    full = "abcdef1234" + "0" * 30
    tips = [{"id": "t7", "lane": "lane6", "rev": stored, "title": "fix", "created": 1.0}]
    sh = Fake(tips, output=f"tip {full} already in master at abc1234: no checks\n",
              mark=(mark_ok, "database locked"))
    event, _ = am.step(sh, "mml", "m")
    assert "already in master at abc1234" in event and "no checks" in event
    assert ("marked merged" in event) == mark_ok
    if not mark_ok:
        assert event.endswith("but `servbot tip merged t7` failed: database locked")
    assert sh.marked == [("t7", "abc1234")]


def test_recipewire1_contained_output_must_match_stored_prefix():
    sh = Fake(TIPS, output=f"tip {'a' * 40} already in master at abc1234: no checks\n")
    assert "already in master" not in am.step(sh, "mml", "m")[0]


# m7-sluser1: the automerge unit pushes the integration branch after a merged gate, behind config/orch.yaml's automerge.push (default off).
MERGED = f"AUTOMERGE merged lane6 {'1' * 40} (tip t7) as abc1234"


def test_push_is_off_by_default_and_nothing_is_pushed():
    sh = Fake(TIPS)
    assert am.step(sh, "mml", "bash m.sh")[0] == MERGED and sh.pushes is None


def test_with_the_flag_on_a_merge_is_pushed_plainly(monkeypatch):
    monkeypatch.setenv("MML_INTEGRATION_BRANCH", "mml1-1.0")
    sh = Fake(TIPS)
    sh.push_cfg = (True, "origin")
    assert am.step(sh, "mml", "bash m.sh")[0] == MERGED + "; pushed origin/mml1-1.0"
    assert sh.pushes == [("origin", "mml1-1.0")]


def test_a_failed_push_is_said_in_the_event(monkeypatch):
    monkeypatch.setenv("MML_INTEGRATION_BRANCH", "mml1-1.0")
    sh = Fake(TIPS)
    sh.push_cfg, sh.push_rc, sh.push_out = (True, "origin"), 1, "! [rejected] mml1-1.0 -> mml1-1.0 (non-fast-forward)\n"
    assert am.step(sh, "mml", "bash m.sh")[0] == MERGED + "; push FAILED (exit 1): ! [rejected] mml1-1.0 -> mml1-1.0 (non-fast-forward)"


def test_no_push_when_the_branch_moved_or_the_config_is_unreadable_or_the_merge_failed(monkeypatch):
    monkeypatch.setenv("MML_INTEGRATION_BRANCH", "mml1-1.0")
    sh = Fake(TIPS)
    sh.push_cfg, sh.branch_at = (True, "origin"), "f" * 40
    assert am.step(sh, "mml", "bash m.sh")[0] == MERGED + "; push skipped: mml1-1.0 is at ffffffffff, not the merged abc1234"
    sh = Fake(TIPS)
    sh.push_cfg = ValueError("config/orch.yaml: not YAML")
    assert am.step(sh, "mml", "bash m.sh")[0] == MERGED + "; push skipped: config/orch.yaml: not YAML"
    sh = Fake(TIPS, rc=1, output="CHECK FAILED (make check)\n")
    sh.push_cfg = (True, "origin")
    assert "merge FAILED" in am.step(sh, "mml", "bash m.sh")[0] and sh.pushes is None


def test_push_config_reads_the_tracked_file_and_its_overlay(tmp_path):
    assert am.push_config(tmp_path) == (False, "origin")                          # no file: off
    (tmp_path / "config/local").mkdir(parents=True)
    (tmp_path / "config/orch.yaml").write_text("overlay: local/orch.local.yaml\nautomerge:\n  push: false\n  remote: origin\n")
    assert am.push_config(tmp_path) == (False, "origin")
    (tmp_path / "config/local/orch.local.yaml").write_text("automerge: {push: true}\n")
    assert am.push_config(tmp_path) == (True, "origin")
    (tmp_path / "config/local/orch.local.yaml").write_text("automerge: {push: 'yes'}\n")
    with pytest.raises(ValueError, match="true/false"):
        am.push_config(tmp_path)
    (tmp_path / "config/local/orch.local.yaml").write_text("automerge: {push: true, remote: '-f origin'}\n")
    with pytest.raises(ValueError):
        am.push_config(tmp_path)


# m7-sluser1fix1 (review of m7-sluser1 r1, P2 #2): an overlay whose `automerge:` is not a mapping replaces the tracked mapping; it is a
# ValueError (so `push skipped`), never an AttributeError that loses the merged event.
NOT_A_MAPPING = ["automerge: true\n", "automerge: false\n", "automerge: 'push'\n", "automerge: [push]\n", "automerge: 1\n"]


def overlay_config(tmp_path, overlay_text):
    (tmp_path / "config/local").mkdir(parents=True, exist_ok=True)
    (tmp_path / "config/orch.yaml").write_text("overlay: local/orch.local.yaml\nautomerge:\n  push: false\n  remote: origin\n")
    (tmp_path / "config/local/orch.local.yaml").write_text(overlay_text)


@pytest.mark.parametrize("overlay_text", NOT_A_MAPPING)
def test_push_config_rejects_a_section_that_is_not_a_mapping(tmp_path, overlay_text):
    overlay_config(tmp_path, overlay_text)
    with pytest.raises(ValueError, match="automerge must be a mapping"):
        am.push_config(tmp_path)


def test_push_config_rejects_a_file_that_is_not_a_mapping_and_takes_an_empty_section_as_defaults(tmp_path):
    (tmp_path / "config").mkdir()
    (tmp_path / "config/orch.yaml").write_text("- automerge\n")
    with pytest.raises(ValueError, match="not a mapping"):
        am.push_config(tmp_path)
    (tmp_path / "config/orch.yaml").write_text("automerge:\n")
    assert am.push_config(tmp_path) == (False, "origin")


@pytest.mark.parametrize("overlay_text", NOT_A_MAPPING)
def test_the_merged_event_survives_an_overlay_section_that_is_not_a_mapping(tmp_path, monkeypatch, overlay_text):
    monkeypatch.setenv("MML_INTEGRATION_BRANCH", "mml1-1.0")
    overlay_config(tmp_path, overlay_text)
    sh = Fake(TIPS)
    sh.push_config = lambda: am.push_config(tmp_path)                   # the real reader, as the shell's
    event = am.step(sh, "mml", "bash m.sh")[0]
    assert event.startswith(MERGED + "; push skipped: ") and "automerge must be a mapping" in event
    assert sh.marked and sh.pushes is None


def test_the_tracked_config_ships_with_push_off():
    import cfgoverlay
    assert cfgoverlay.load(ROOT / "config/orch.yaml", overlay=False)["automerge"] == {"push": False, "remote": "origin", "batch": True,
                                                                                        "batch_cap": 4}


def test_shell_push_is_a_plain_push_to_a_bare_remote(tmp_path, monkeypatch):
    """The real Shell.push and branch_sha on a temporary repository: a fast-forward goes, a rewritten branch is refused (no force)."""
    monkeypatch.setenv("MML_INTEGRATION_BRANCH", "mml1-1.0")
    g = lambda *a, cwd=tmp_path / "w": subprocess.run(["git", *a], cwd=cwd, check=True, capture_output=True, text=True).stdout.strip()
    subprocess.run(["git", "init", "-q", "--bare", str(tmp_path / "r.git")], check=True)
    subprocess.run(["git", "init", "-q", "-b", "mml1-1.0", str(tmp_path / "w")], check=True)
    g("-c", "user.name=t", "-c", "user.email=t@t", "commit", "-q", "--allow-empty", "-m", "a")
    g("remote", "add", "origin", str(tmp_path / "r.git"))
    sh = am.Shell(tmp_path / "w")
    assert sh.branch_sha("mml1-1.0") == g("rev-parse", "HEAD") and sh.branch_sha("nope") is None
    assert sh.push("origin", "mml1-1.0")[0] == 0
    assert g("rev-parse", "mml1-1.0", cwd=tmp_path / "r.git") == g("rev-parse", "HEAD")
    g("-c", "user.name=t", "-c", "user.email=t@t", "commit", "-q", "--amend", "--allow-empty", "-m", "b")
    rc, out = sh.push("origin", "mml1-1.0")
    assert rc != 0 and "rejected" in out                                          # never forced


@pytest.mark.parametrize("state", ["active", "unknown", "ended", "reusable"])
def test_part_rerun_never_rekeys_the_build_or_siblings(tmp_path, state, capsys):
    key = "mml-mergetests-" + "f"*64 + "-0"
    line = CF_JOB.replace("mml-merge-decomp-" + "7"*12, key)
    sh, asked, _ = held_rerun_walk(tmp_path, line, (state, "scheduler"))
    assert asked == [(HELD_JOB, key)]
    assert HELD_JOB in capsys.readouterr().out
    prefix = ["env", "MML_ORCH_PART_RERUN=" + key] if state == "ended" else []
    assert sh.ran[1] == prefix + sh.ran[0]


@pytest.mark.parametrize("active,state,want", [(False, "done", "reusable"), (None, "failed", "unknown"),
                                              (True, "running", "active"), (False, "failed", "ended")])
def test_part_rerun_status(monkeypatch, active, state, want):
    key = "mml-mergetests-" + "a"*64
    record = dict(id=HELD_JOB, key=key, state=state, active=active, exit=0 if state == "done" else 1)
    monkeypatch.setattr(am.subprocess, "run", lambda *a, **k: am.subprocess.CompletedProcess(a, 0, json.dumps(record)))
    assert am.mjs_job_state(HELD_JOB, key)[0] == want


# ---- m7-droptip20a: re-read each tip directly before starting the merge command ------------------------------------------------

REAL_T1308_DROPPED = {
    "id": "t1308", "queue": "mml", "lane": "lane6",
    "rev": "288f2a5287ffb01d790bfd31e8ce69028f986b3c",
    "title": "Full names of keys and mouse buttons on the bindings page",
    "tasks": ["mml-m7-bindnames20a-r1"], "fixes": [], "job": "j9259",
    "state": "dropped", "note": None, "merged_as": None, "superseded_by": None,
    "created": 1798238137.5, "closed": 1798241260.1, "contained": [],
    "test": "passed", "status": "dropped", "why": "",
}


@pytest.mark.parametrize("live_patch,want_why", [
    ({"state": "dropped", "status": "dropped"}, "state is dropped"),
    ({"state": "merged", "status": "merged"}, "state is merged"),
    ({"state": "superseded", "status": "superseded"}, "state is superseded"),
    ({"state": "open", "status": "testing"}, "status is testing"),
    ({"state": "open", "status": "ready", "rev": "9" * 40}, "revision moved"),
])
def test_single_merge_skips_dropped_or_moved_tip_and_merges_next(live_patch, want_why):
    t1 = dict(REAL_T1308_DROPPED, state="open", status="ready")
    t2 = {"id": "t1309", "lane": "lane4", "rev": "3d3c546d282ada4041d12028283a60048083bf0d",
          "title": "Next ready tip", "created": 1798238200.0, "state": "open", "status": "ready"}
    live = {"t1308": {**t1, **live_patch}, "t1309": dict(t2)}
    sh = Fake([t1, t2])
    sh.tip = lambda tid: live.get(tid)
    notes = []
    event, _ = am.step(sh, "mml", "bash m.sh", note=notes.append)
    assert sh.ran == [["bash", "m.sh", "lane4", t2["rev"], "Next ready tip"]]
    assert sh.marked == [("t1309", "abc1234")]
    assert "tip t1309" in event and any("skipping tip t1308" in n and want_why in n for n in notes)


def test_rerun_skips_dropped_tip_and_merges_next():
    t1 = dict(REAL_T1308_DROPPED, state="open", status="ready")
    t2 = {"id": "t1309", "lane": "lane4", "rev": "3d3c546d282ada4041d12028283a60048083bf0d",
          "title": "Next ready tip", "created": 1798238200.0, "state": "open", "status": "ready"}
    live = {"t1308": dict(REAL_T1308_DROPPED), "t1309": dict(t2)}
    sh = Fake([t1, t2])
    sh.reruns = {"t1308": {"rev": t1["rev"], "count": 1, "asks": 1}}
    sh.tip = lambda tid: live.get(tid)
    notes = []
    event, _ = am.step(sh, "mml", "bash m.sh", note=notes.append)
    assert sh.ran == [["bash", "m.sh", "lane4", t2["rev"], "Next ready tip"]]
    assert any("skipping tip t1308" in n and "state is dropped" in n for n in notes)
    assert "tip t1309" in event


@pytest.mark.parametrize("bad_live", [
    None,
    {"id": "other", "state": "open", "status": "ready", "rev": REAL_T1308_DROPPED["rev"]},
    {"id": "t1308", "state": "weird", "status": "ready", "rev": REAL_T1308_DROPPED["rev"]},
    {"id": "t1308", "state": "open", "status": "ready", "rev": ""},
])
def test_unreadable_tip_is_not_merged_in_that_poll_and_retried_next_poll(bad_live):
    t1 = dict(REAL_T1308_DROPPED, state="open", status="ready")
    sh = Fake([t1])
    sh.tip = lambda tid: bad_live
    notes = []
    assert am.step(sh, "mml", "bash m.sh", note=notes.append) is None
    assert not sh.ran and not sh.held and not sh.batch_failed
    assert any("t1308" in n and "unreadable" in n for n in notes)
    # Next poll: Servbot answers open and ready -> merges normally (never skipped forever).
    sh.tip = lambda tid: dict(t1)
    event, _ = am.step(sh, "mml", "bash m.sh", note=notes.append)
    assert sh.ran == [["bash", "m.sh", "lane6", t1["rev"], t1["title"]]]
    assert "tip t1308" in event


@pytest.mark.parametrize("outcome", ["nonzero", "timeout", "badjson", "nondict"])
def test_shell_tip_fails_closed(monkeypatch, outcome):
    def fake_run(*a, **k):
        if outcome == "timeout":
            raise subprocess.TimeoutExpired(a[0], 60)
        if outcome == "nonzero":
            return subprocess.CompletedProcess(a[0], 1, "", "servbot: db locked")
        if outcome == "badjson":
            return subprocess.CompletedProcess(a[0], 0, "{bad", "")
        return subprocess.CompletedProcess(a[0], 0, "[]", "")
    monkeypatch.setattr(am.subprocess, "run", fake_run)
    assert am.Shell().tip("t1308") is None


@pytest.mark.parametrize("count", [1, 2])
def test_no_admission_no_hold_or_batch_fallback(count):
    tips = [dict(id=f"t{i}", lane=f"lane{i}", rev=str(i)*40, title="ready", created=i) for i in range(count)]
    shell = Fake(tips, rc=4, output="mergetip.sh: MJS NOT NOW: submission refused")
    shell.batch_cfg = (True, 4)
    assert am.step(shell, "mml", "merge") is None
    assert len(shell.ran) == 1 and len(shell.ran[0]) == 1 + count * 3
    assert not shell.held and not shell.batch_failed and not shell.marked
    print("refused", count, "tips; one attempt, no hold or batch failure")


def test_outage_survives_restart_and_wakes_once_per_edge(tmp_path):
    import os
    orch = tmp_path / ".team/orch"
    orch.mkdir(parents=True)
    wake, pause = orch / "am-mjs.log", orch / "mjs-paused"
    refuse = ["bash", "-c", "echo refused; exit 4"]
    ok = ["bash", "-c", "echo merged"]
    assert am.Shell(tmp_path).merge(refuse)[0] == 4
    assert "AUTOMERGE paused" in wake.read_text()
    os.utime(wake, (1, 1))
    assert am.Shell(tmp_path).merge(ok)[0] == 4
    os.utime(pause, (1, 1))
    assert am.Shell(tmp_path).merge(refuse)[0] == 4 and wake.stat().st_mtime == 1
    os.utime(pause, (1, 1))
    assert am.Shell(tmp_path).merge(ok)[0] == 0 and not pause.exists()
    assert "AUTOMERGE resumed" in wake.read_text()
    os.utime(wake, (1, 1))
    assert am.Shell(tmp_path).merge(ok)[0] == 0 and wake.stat().st_mtime == 1
    print("AUTOMERGE paused once; early retry suppressed; AUTOMERGE resumed once")


def test_healthy_wait_wakes_once(tmp_path, monkeypatch):
    import os
    orch = tmp_path / ".team/orch"
    orch.mkdir(parents=True)
    wake, pause = orch / "am-mjs.log", orch / "mjs-paused"
    wait = ["bash", "-c", "echo 'mergetip.sh: preflight passed'; echo 'missing answer'; exit 4"]
    for elapsed in (0, 7200, 7201, 15000):
        monkeypatch.setattr(am.time, "time", lambda: 10000 + elapsed)
        if elapsed:
            os.utime(pause, (1, 1))
            os.utime(wake, (1, 1))
        assert am.Shell(tmp_path).merge(wait)[0] == 4
        text = wake.read_text()
        print(elapsed, text)
        assert (wake.stat().st_mtime != 1) == (elapsed in (0, 7201))
        if elapsed > 7200:
            assert text == "AUTOMERGE waiting over 2h: missing answer\n"
            assert "after successful preflight" not in text
        else:
            assert "waiting over 2h" not in text
    os.utime(pause, (1, 1))
    assert am.Shell(tmp_path).merge(["true"])[0] == 0 and not pause.exists()


def test_wait_over_2h_with_interleaved_outage_states_no_cause(tmp_path, monkeypatch):
    import os
    orch = tmp_path / ".team/orch"
    orch.mkdir(parents=True)
    wake, pause = orch / "am-mjs.log", orch / "mjs-paused"
    wait = ["bash", "-c", "echo 'mergetip.sh: preflight passed'; echo 'still waiting'; exit 4"]
    outage = ["bash", "-c", "echo 'MJS NOT NOW: down'; exit 4"]
    # Healthy at 0 min, outage at 30 min, healthy at 125 min: wake says "waiting over 2h" without claiming a cause.
    for elapsed, cmd in ((0, wait), (1800, outage), (7500, wait)):
        monkeypatch.setattr(am.time, "time", lambda: 20000 + elapsed)
        if elapsed:
            os.utime(pause, (1, 1))
            os.utime(wake, (1, 1))
        assert am.Shell(tmp_path).merge(cmd)[0] == 4
    assert wake.read_text() == "AUTOMERGE waiting over 2h: still waiting\n"
    assert "after successful preflight" not in wake.read_text()
