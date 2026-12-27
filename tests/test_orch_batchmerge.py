"""Batch merges (m7-batchmerge1, user ruling RETRO1215-Q1 (a), 2026-12-15): with two or more ready tips automerge stacks them (oldest
first, up to the cap) on one scratch tip and runs ONE merge check; green lands them all, each tip closed at its own merge commit; a tip
whose scratch merge conflicts leaves the batch and stays open; a tip another batch tip holds is closed with it; red merges them one at a
time, oldest first. A single ready tip keeps today's path. Part 1 drives tools/orch_automerge.py's step() with a fake shell; part 2
runs the real tools/orch/mergetip.sh batch form in a temporary repository with the synthetic MJS (tests/orch_mjs.py), whose worker is
the real tools/orch/mjs_checks.sh."""
import json
import os
import shutil
import subprocess
import sys
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
sys.path.insert(0, str(ROOT / "tests"))
import orch_automerge as am  # noqa: E402
from orch_mjs import install, install_value_build_tools, setup  # noqa: E402
from test_orch_automerge import Fake  # noqa: E402

R1, R2, R3, R4 = ("1" * 40, "2" * 40, "3" * 40, "4" * 40)
M1, M2, M3 = ("a" * 40, "b" * 40, "c" * 40)


def tips(*specs):
    return [{"id": f"t{i}", "lane": lane, "rev": rev, "title": f"task {i}", "created": float(i)} for i, lane, rev in specs]


class Batch(Fake):
    """Batch mode on; the merge command answers from a script of (rc, output), one per call."""
    batch_cfg = (True, 4)

    def __init__(self, tips, script):
        super().__init__(tips)
        self.script = list(script)

    def merge(self, argv):
        self.ran.append(argv)
        return self.script.pop(0)


def merged_lines(*pairs):
    return "".join(f"BATCH merged {lane} {rev} as {m}\n" for lane, rev, m in pairs)


# --- part 1: the automerge step -------------------------------------------------------------------------------------------------
def test_a_batch_of_three_all_green_lands_all_each_at_its_own_merge_commit():
    ts = tips((1, "lane6", R1), (2, "decomp", R2), (3, "lane3", R3))
    sh = Batch(list(reversed(ts)), [(0, "x\n" + merged_lines(("lane6", R1, M1), ("decomp", R2, M2), ("lane3", R3, M3)))])
    event, tail = am.step(sh, "mml", "bash tools/orch/mergetip.sh")
    assert sh.ran == [["bash", "tools/orch/mergetip.sh", "lane6", R1, "task 1", "decomp", R2, "task 2", "lane3", R3, "task 3"]]
    assert sh.marked == [("t1", M1[:10]), ("t2", M2[:10]), ("t3", M3[:10])]
    assert event == (f"AUTOMERGE batch merged 3 tips at abc1234: tip t1 (lane6 111111111) as {M1[:10]}; tip t2 (decomp 222222222) as"
                     f" {M2[:10]}; tip t3 (lane3 333333333) as {M3[:10]}")
    assert tail[-1] == f"BATCH merged lane3 {R3} as {M3}" and not sh.batch_failed and not sh.held


def test_the_cap_bounds_the_batch_oldest_first():
    ts = tips((1, "a", R1), (2, "b", R2), (3, "c", R3), (4, "d", R4))
    sh = Batch(ts, [(0, merged_lines(("a", R1, M1), ("b", R2, M2)))])
    sh.batch_cfg = (True, 2)
    am.step(sh, "mml", "m")
    assert sh.ran == [["m", "a", R1, "task 1", "b", R2, "task 2"]] and [t for t, _ in sh.marked] == ["t1", "t2"]


def test_a_conflicting_tip_leaves_the_batch_and_stays_open():
    ts = tips((1, "lane6", R1), (2, "decomp", R2), (3, "lane3", R3))
    out = (merged_lines(("lane6", R1, M1)) + f"BATCH dropped decomp {R2}: MERGE CONFLICT in decomp: 1 file(s) left for the orchestrator:"
           " docs/x.md (left out of the batch; it stays open)\n" + merged_lines(("lane3", R3, M3)))
    sh = Batch(ts, [(0, out)])
    event, _ = am.step(sh, "mml", "m")
    assert sh.marked == [("t1", M1[:10]), ("t3", M3[:10])]                    # t2 not closed: the next poll merges it alone
    assert "AUTOMERGE batch merged 2 tips" in event and "; tip t2 (decomp 222222222) left out: MERGE CONFLICT in decomp" in event
    assert not sh.batch_failed                                               # a conflict is no red batch


def test_a_red_batch_falls_back_to_one_tip_at_a_time_oldest_first():
    ts = tips((1, "lane6", R1), (2, "decomp", R2), (3, "lane3", R3))
    sh = Batch(ts, [(1, "CHECK FAILED (make check) in batch (nothing merged; MJS 261215-000000-abcdef; see L)\n"),
                    (0, "merged lane6 as abc1234\n")])
    notes = []
    event, tail = am.step(sh, "mml", "m", note=notes.append)
    assert len(sh.ran[0]) == 10 and sh.ran[1] == ["m", "lane6", R1, "task 1"]        # the batch, then the oldest alone in this poll
    assert event == f"AUTOMERGE merged lane6 {R1} (tip t1) as abc1234" and sh.marked == [("t1", "abc1234")]
    assert sh.batch_failed == {"t1": R1, "t2": R2, "t3": R3} and not sh.held       # no CHECK FAILED hold from the batch itself
    assert notes[0].startswith("orch_automerge: batch of 3 (tip t1 (lane6 111111111), ") and "one at a time" in notes[0]
    assert tail[0] == notes[0] and "CHECK FAILED (make check) in batch" in tail[1]
    # the next poll: t1 merged; t2 and t3 stay one at a time (oldest first) until their revision changes
    sh.tips, sh.script = ts[1:], [(0, "merged decomp as abc1234\n")]
    am.step(sh, "mml", "m")
    assert sh.ran[2] == ["m", "decomp", R2, "task 2"] and sh.batch_failed == {"t2": R2, "t3": R3}   # t1's entry pruned
    # a new revision of t3 and a new tip t4: t2 is still the oldest, merged alone; then t3 (new rev) and t4 batch again
    sh.tips = [dict(ts[2], rev=R4), *tips((4, "lane9", R1))]
    sh.script = [(0, merged_lines(("lane3", R4, M3), ("lane9", R1, M1)))]
    am.step(sh, "mml", "m")
    assert sh.ran[3] == ["m", "lane3", R4, "task 3", "lane9", R1, "task 4"] and sh.batch_failed == {}


def test_a_failed_batch_tip_ahead_keeps_the_newer_ones_waiting():
    """Oldest first: a tip of a red batch at the head of the list goes alone even when two newer ones could batch."""
    ts = tips((1, "a", R1), (2, "b", R2), (3, "c", R3))
    sh = Batch(ts, [(0, "merged a as abc1234\n")])
    sh.batch_failed = {"t1": R1}
    am.step(sh, "mml", "m")
    assert sh.ran == [["m", "a", R1, "task 1"]]


def test_a_contained_tip_is_dropped_and_closed_with_the_tip_that_holds_it():
    ts = tips((1, "lane6", R1), (2, "lane6", R2), (3, "lane3", R3))      # t1 kept open with `servbot tip add --keep`; t2 holds it
    sh = Batch(ts, [(0, merged_lines(("lane6", R2, M2), ("lane3", R3, M3)))])
    sh.ancestors = {(R1, R2)}
    event, _ = am.step(sh, "mml", "m")
    assert sh.ran == [["m", "lane6", R2, "task 2", "lane3", R3, "task 3"]]
    assert sh.marked == [("t2", M2[:10]), ("t3", M3[:10]), ("t1", M2[:10])]
    assert "tip t1 (lane6 111111111) as " + M2[:10] in event


def test_a_held_tip_whose_holder_misses_the_cap_keeps_its_own_place():
    """Today's list (2026-12-15 dry run): t1070 is held by t1076, the newest; when t1076 misses the batch (past the cap even with
    the held tip's slot free), t1070 is merged in its own place (oldest first), never left waiting behind newer tips."""
    R5, R6 = "5" * 40, "6" * 40
    ts = tips((1, "a", R1), (2, "b", R2), (3, "c", R3), (4, "d", R4), (5, "e", R5), (6, "b", R6))
    sh = Batch(ts, [(0, merged_lines(("a", R1, M1), ("b", R2, M2), ("c", R3, M3), ("d", R4, M1)))])
    sh.ancestors = {(R2, R6)}
    sh.batch_cfg = (True, 4)
    am.step(sh, "mml", "m")
    assert sh.ran == [["m", "a", R1, "task 1", "b", R2, "task 2", "c", R3, "task 3", "d", R4, "task 4"]]
    assert [t for t, _ in sh.marked] == ["t1", "t2", "t3", "t4"]
    sh = Batch(ts, [(0, merged_lines(("a", R1, M1), ("c", R3, M3), ("d", R4, M1), ("e", R5, M3), ("b", R6, M2)))])
    sh.ancestors, sh.batch_cfg = {(R2, R6)}, (True, 5)                      # with room for the holder: t2 is closed with t6
    am.step(sh, "mml", "m")
    assert sh.ran == [["m", "a", R1, "task 1", "c", R3, "task 3", "d", R4, "task 4", "e", R5, "task 5", "b", R6, "task 6"]]
    assert ("t2", M2[:10]) in sh.marked


def test_two_tips_at_one_revision_merge_once():
    ts = tips((1, "lane6", R1), (2, "lane6", R1), (3, "lane3", R3))
    sh = Batch(ts, [(0, merged_lines(("lane6", R1, M1), ("lane3", R3, M3)))])
    am.step(sh, "mml", "m")
    assert sh.ran == [["m", "lane6", R1, "task 1", "lane3", R3, "task 3"]] and ("t2", M1[:10]) in sh.marked


def test_a_tip_mergetip_finds_contained_is_closed_at_the_sha_it_names():
    ts = tips((1, "lane6", R1), (2, "lane3", R3))
    sh = Batch(ts, [(0, f"BATCH contained lane6 {R1} in {M2}\n" + merged_lines(("lane3", R3, M3)))])
    am.step(sh, "mml", "m")
    assert sh.marked == [("t1", M2[:10]), ("t2", M3[:10])]


def test_a_single_ready_tip_keeps_todays_path():
    sh = Batch(tips((1, "lane6", R1)), [(0, "merged lane6 as abc1234\n")])
    event, _ = am.step(sh, "mml", "bash m.sh")
    assert sh.ran == [["bash", "m.sh", "lane6", R1, "task 1"]] and event == f"AUTOMERGE merged lane6 {R1} (tip t1) as abc1234"


def test_batch_off_keeps_todays_path():
    sh = Batch(tips((1, "a", R1), (2, "b", R2)), [(0, "merged a as abc1234\n")])
    sh.batch_cfg = (False, 4)
    am.step(sh, "mml", "m")
    assert sh.ran == [["m", "a", R1, "task 1"]]


def test_an_unreadable_batch_config_is_said_and_the_poll_goes_one_at_a_time():
    sh = Batch(tips((1, "a", R1), (2, "b", R2)), [(0, "merged a as abc1234\n")])
    sh.batch_cfg = ValueError("config/orch.yaml: automerge.batch must be true/false")
    notes = []
    am.step(sh, "mml", "m", note=notes.append)
    assert sh.ran == [["m", "a", R1, "task 1"]] and notes == ["orch_automerge: batch mode off this poll: config/orch.yaml:"
                                                                 " automerge.batch must be true/false"]


def test_a_rerun_or_untitled_tip_ends_the_run():
    ts = tips((1, "a", R1), (2, "b", R2), (3, "c", R3))
    sh = Batch(ts, [(0, "merged a as abc1234\n")])
    sh.reruns = {"t2": {"rev": R2, "count": 1, "asks": 1}}                  # t2 keeps its own rerun key: t1 alone is no batch
    am.step(sh, "mml", "m")
    assert sh.ran == [["m", "a", R1, "task 1"]]
    ts[1]["title"] = ""
    sh = Batch(ts, [(0, "merged a as abc1234\n")])
    am.step(sh, "mml", "m")
    assert sh.ran == [["m", "a", R1, "task 1"]]


def test_a_gate_or_busy_refusal_of_the_batch_is_not_now():
    sh = Batch(tips((1, "a", R1), (2, "b", R2)), [(3, "mergetip.sh: gate 412 is running (.team/orch/gate.lock); not merging\n"),
                                                  (3, "mergetip.sh: another mergetip.sh is running (.team/orch/mergetip.lock)\n")])
    heard, busy = [], []
    assert am.step(sh, "mml", "m", say=heard.append, busy=busy.append) is None and heard == ["412"]
    assert am.step(sh, "mml", "m", say=heard.append, busy=busy.append) is None and busy == ["another mergetip.sh is running"]
    assert not sh.batch_failed and not sh.marked


def test_the_dry_run_prints_the_batch_it_would_build_and_merges_nothing():
    ts = tips((1, "lane6", R1), (2, "lane6", R2), (3, "lane3", R3))
    sh = Batch(ts, [])
    sh.ancestors = {(R1, R2)}
    event, _ = am.step(sh, "mml", "bash tools/orch/mergetip.sh", dry_run=True)
    assert event.startswith("AUTOMERGE dry run: would batch-merge 2 tips, oldest first: tip t2 (lane6 222222222), tip t3 (lane3"
                            " 333333333); tip t1 (lane6 111111111) is held by tip t2: closed with it; with: bash tools/orch/mergetip.sh lane6 ")
    assert sh.ran == [] and sh.marked == []


def test_the_tracked_config_turns_batch_on_and_the_overlay_turns_it_off(tmp_path):
    (tmp_path / "config/local").mkdir(parents=True)
    shutil.copyfile(ROOT / "config/orch.yaml", tmp_path / "config/orch.yaml")
    assert am.batch_config(tmp_path) == (True, 4)
    (tmp_path / "config/local/orch.local.yaml").write_text("automerge: {batch: false}\n")
    assert am.batch_config(tmp_path) == (False, 4)
    (tmp_path / "config/local/orch.local.yaml").write_text("automerge: {batch_cap: 1}\n")
    with pytest.raises(ValueError):
        am.batch_config(tmp_path)
    assert am.batch_config(tmp_path / "missing") == (False, am.BATCH_CAP)     # no config: today's one-tip path


# --- part 2: mergetip.sh's batch form, end to end with the synthetic MJS -----------------------------------------------------------
def git(repo, *args):
    return subprocess.run(["git", *args], cwd=repo, text=True, capture_output=True).stdout


@pytest.fixture
def repo(tmp_path, monkeypatch):
    setup(tmp_path / "mjs", monkeypatch)
    monkeypatch.setenv("MERGETESTS_WORKERS", "0")
    r = tmp_path / "repo"
    r.mkdir()
    git(r, "init", "-q", "-b", "master")
    git(r, "config", "user.name", "Batchmerge test")
    git(r, "config", "user.email", "batchmerge@example.invalid")
    (r / "tools/orch").mkdir(parents=True)
    install(r)
    shutil.copyfile(ROOT / "tools/branches.py", r / "tools/branches.py")
    shutil.copyfile(ROOT / "tools/gitrec.py", r / "tools/gitrec.py")       # mergetests.py --base-compare imports it
    (r / "config").mkdir(exist_ok=True)
    (r / "config/branches.yaml").write_text("integration: master\nrelease_1_0_tag: null\n")
    for f in ("mergetip.sh", "mergetests.py"):
        shutil.copyfile(ROOT / "tools/orch" / f, r / "tools/orch" / f)
    shutil.copytree(ROOT / "tools/orch/pytest_hook", r / "tools/orch/pytest_hook")
    (r / ".venv/bin").mkdir(parents=True)
    # An exec wrapper, not a symlink: a symlinked venv python with no pyvenv.cfg beside it
    # cannot find its stdlib on the farm ("No module named 'encodings'", MJS 261215-090440-3150a1).
    py = r / ".venv/bin/python"
    py.write_text(f"#!/bin/sh\nexec '{sys.executable}' \"$@\"\n")
    py.chmod(0o755)
    (r / "configure.py").write_text("")
    (r / ".gitignore").write_text(".venv/\n.team/\n")
    (r / "include").mkdir()
    for name in ("a", "b", "c", "value"):
        (r / f"include/{name}.h").write_text(f"#define {name.upper()} 1\n")
    (r / "tests").mkdir(exist_ok=True)      # install() made it
    (r / "tests/test_value.py").write_text(
        "from pathlib import Path\n\n\ndef test_value():\n    assert '1' in (Path(__file__).parents[1] / 'include' / 'value.h').read_text()\n")
    git(r, "add", ".")
    git(r, "commit", "-qm", "init")
    fake = tmp_path / "fakebin"
    install_value_build_tools(fake)
    return r, fake, tmp_path


def lane(r, name, path, text):
    git(r, "checkout", "-q", "-b", name, "master")
    (r / path).write_text(text)
    git(r, "commit", "-qam", name)
    tip = git(r, "rev-parse", "HEAD").strip()
    git(r, "checkout", "-q", "master")
    return tip


def mergetip(r, fake, tmp, *args, **env):
    e = dict(os.environ, PATH=f"{fake}:{os.environ['PATH']}")
    e.update({"MERGETESTS_PYTEST": f"{sys.executable} -m pytest --basetemp {tmp / 'bt'}", **env})
    return subprocess.run(["bash", "tools/orch/mergetip.sh", *args], cwd=r, env=e, text=True, capture_output=True,
                          stdin=subprocess.DEVNULL)


def batch_lines(out, what):
    return [x.split() for x in out.splitlines() if x.startswith(f"BATCH {what} ")]


def test_mergetip_stacks_three_tips_with_one_check_and_names_each_merge(repo):
    r, fake, tmp = repo
    t1, t2, t3 = (lane(r, n, f"include/{f}.h", f"#define {f.upper()} 2\n") for n, f in (("l1", "a"), ("l2", "b"), ("l3", "c")))
    head = git(r, "rev-parse", "HEAD").strip()
    res = mergetip(r, fake, tmp, "l1", t1, "task one", "l2", t2, "task two", "l3", t3, "task three")
    assert res.returncode == 0, res.stdout + res.stderr
    merged = batch_lines(res.stdout, "merged")
    assert [(x[2], x[3]) for x in merged] == [("l1", t1), ("l2", t2), ("l3", t3)]
    chain = git(r, "rev-list", "--first-parent", f"{head}..HEAD").split()[::-1]
    assert chain == [x[5] for x in merged]                                           # each tip's own merge commit, oldest first
    assert [git(r, "log", "-1", "--format=%s", c).strip() for c in chain] == [f"Merge l1 at {t1}: task one", f"Merge l2 at {t2}: task two",
                                                                      f"Merge l3 at {t3}: task three"]
    assert [git(r, "rev-parse", f"{c}^2").strip() for c in chain] == [t1, t2, t3]
    log = (r / ".team/orch/merge.log").read_text().splitlines()
    assert len(log) == 3 and all("(batch of 3 at " in x for x in log) and log[1].split()[3:5] == ["l2", t2]
    jobs = [p for p in (tmp / "mjs").glob("*.json")]
    assert len(jobs) == 1                                                            # ONE merge check for the three tips
    assert not (r / ".team/orch/merge-conflict").exists() and git(r, "status", "--porcelain") == ""


def test_mergetip_drops_a_tip_that_conflicts_with_an_earlier_one(repo):
    r, fake, tmp = repo
    t1 = lane(r, "l1", "include/a.h", "#define A 2\n")
    t2 = lane(r, "l2", "include/a.h", "#define A 3\n")                              # same line as l1: conflicts on the stack
    t3 = lane(r, "l3", "include/c.h", "#define C 2\n")
    res = mergetip(r, fake, tmp, "l1", t1, "one", "l2", t2, "two", "l3", t3, "three")
    assert res.returncode == 0, res.stdout + res.stderr
    assert [(x[2], x[3]) for x in batch_lines(res.stdout, "merged")] == [("l1", t1), ("l3", t3)]
    dropped = batch_lines(res.stdout, "dropped")
    assert [(x[2], x[3].rstrip(":")) for x in dropped] == [("l2", t2)] and "stays open" in res.stdout
    assert git(r, "merge-base", "--is-ancestor", t2, "HEAD") == "" and (r / "include/a.h").read_text() == "#define A 2\n"
    assert not (r / ".team/orch/merge-conflict").exists() and not (r / ".git/MERGE_HEAD").exists()
    assert subprocess.run(["git", "merge-base", "--is-ancestor", t2, "HEAD"], cwd=r).returncode == 1


@pytest.mark.parametrize("cut", [False, True])
def test_mergetip_red_batch_merges_nothing_and_keeps_no_scratch_merge(repo, cut):
    r, fake, tmp = repo
    t1 = lane(r, "l1", "include/a.h", "#define A 2\n")
    t2 = lane(r, "l2", "include/value.h", "#define VALUE 2\n")
    head = git(r, "rev-parse", "HEAD")
    res = mergetip(r, fake, tmp, "l1", t1, "one", "l2", t2, "two", MERGETESTS_CAP="0.001" if cut else "180")
    assert res.returncode == 1, res.stdout + res.stderr
    last = res.stdout.strip().splitlines()[-1]
    assert "CHECK FAILED (" in last and "in batch (nothing merged" in last, last
    if not cut:
        log = (r / ".team/orch/mergetip.log").read_text()
        assert ": 1 new: tests/test_value.py::test_value; 0 shared" in log, log
    assert ("tests/test_value.py" if cut else "tests/test_value.py::test_value") in last, last
    assert git(r, "rev-parse", "HEAD") == head and git(r, "status", "--porcelain") == ""
    assert not (r / ".team/orch/merge-conflict").exists() and not (r / ".team/orch/merge.log").exists()


def test_mergetip_a_tip_already_on_the_stack_is_contained(repo):
    r, fake, tmp = repo
    t1 = lane(r, "l1", "include/a.h", "#define A 2\n")
    git(r, "checkout", "-q", "l1")
    (r / "include/b.h").write_text("#define B 2\n")
    git(r, "commit", "-qam", "l1 more")
    t1b = git(r, "rev-parse", "HEAD").strip()
    git(r, "checkout", "-q", "master")
    res = mergetip(r, fake, tmp, "l1", t1b, "newer", "l1", t1, "older")
    assert res.returncode == 0, res.stdout + res.stderr
    (m,) = batch_lines(res.stdout, "merged")
    (c,) = batch_lines(res.stdout, "contained")
    assert (m[2], m[3]) == ("l1", t1b) and (c[2], c[3], c[5]) == ("l1", t1, m[5])


def test_mergetip_one_tip_is_todays_path(repo):
    r, fake, tmp = repo
    t1 = lane(r, "l1", "include/a.h", "#define A 2\n")
    res = mergetip(r, fake, tmp, "l1", t1, "one")
    assert res.returncode == 0, res.stdout + res.stderr
    assert "BATCH" not in res.stdout and git(r, "log", "-1", "--format=%s").strip() == f"Merge l1 at {t1}: one"
    assert "(batch of" not in (r / ".team/orch/merge.log").read_text()
    assert mergetip(r, fake, tmp, "l1", t1).returncode == 2                         # a triple short: usage


# --- m7-batchmerge1fix1: demotion permissions per tip; only the final build's BATCH records -------------------------------------
# A stand-in for tools/demotecheck.py (its CLI and its summary line): the brief names and the demotions of each tip come from a spec
# file, so the batch's own plumbing (which tip's names reach which tip's check) is what these tests prove.
FAKE_DEMOTECHECK = '''import json
import sys
spec = json.load(open(SPEC))
a = sys.argv[1:]
tip = a[0]
if "--list-named" in a:
    for n in spec["named"].get(tip, []):
        print(n)
    sys.exit(0)
allow = [a[i + 1] for i, x in enumerate(a) if x == "--allow"]
dem = spec["demotes"].get(tip, [])
unnamed = [d for d in dem if d not in allow]
print(f"demotecheck: {len(dem)} demotion(s), {len(unnamed)} not named, 0 promotion(s) (base..tip, 1 unit file(s) read)"
      + (": " + ", ".join(unnamed) if unnamed else ""))
sys.exit(1 if unnamed else 0)
'''


def with_demotecheck(r, tmp):
    spec = tmp / "demote-spec.json"
    (r / "tools/demotecheck.py").write_text(f"SPEC = {str(spec)!r}\n" + FAKE_DEMOTECHECK)
    git(r, "add", "tools/demotecheck.py")
    git(r, "commit", "-qm", "demotecheck stand-in")
    return lambda named, demotes: spec.write_text(json.dumps({"named": named, "demotes": demotes}))


def test_mergetip_a_demotion_one_tips_brief_names_does_not_allow_it_in_another_tip(repo):
    r, fake, tmp = repo
    spec = with_demotecheck(r, tmp)
    t1 = lane(r, "l1", "include/a.h", "#define A 2\n")
    t2 = lane(r, "l2", "include/b.h", "#define B 2\n")
    spec({t1: ["unit:F"]}, {t2: ["unit:F"]})                   # A's brief names F but A demotes nothing; B demotes F unnamed
    head = git(r, "rev-parse", "HEAD")
    res = mergetip(r, fake, tmp, "l1", t1, "one", "l2", t2, "two")
    assert res.returncode == 1, res.stdout + res.stderr
    assert "CHECK FAILED (demotions no brief names: unit:F) in batch (nothing merged" in res.stdout
    assert git(r, "rev-parse", "HEAD") == head and not batch_lines(res.stdout, "merged")


@pytest.mark.parametrize("own_brief", [True, False])
def test_mergetip_a_demotion_its_own_brief_or_a_manual_allow_names_merges(repo, own_brief):
    r, fake, tmp = repo
    spec = with_demotecheck(r, tmp)
    t1 = lane(r, "l1", "include/a.h", "#define A 2\n")
    t2 = lane(r, "l2", "include/b.h", "#define B 2\n")
    spec({t2: ["unit:F"]} if own_brief else {}, {t2: ["unit:F"]})
    res = mergetip(r, fake, tmp, "l1", t1, "one", "l2", t2, "two", **({} if own_brief else {"MERGETIP_ALLOW_DEMOTE": "unit:F"}))
    assert res.returncode == 0, res.stdout + res.stderr
    assert [(x[2], x[3]) for x in batch_lines(res.stdout, "merged")] == [("l1", t1), ("l2", t2)]


def test_a_rebuilt_batch_counts_only_its_final_build_dropped_then_merged():
    ts = tips((1, "lane6", R1), (2, "decomp", R2))
    out = (f"BATCH build on {R4}\nBATCH dropped decomp {R2}: CONFLICT include/b.h (left out of the batch; it stays open)\n"
           f"mergetip.sh: master moved during MJS x; rebuilding from its new HEAD\nBATCH build on {M3}\n"
           + merged_lines(("lane6", R1, M1), ("decomp", R2, M2)))
    sh = Batch(list(reversed(ts)), [(0, out)])
    event, _ = am.step(sh, "mml", "bash tools/orch/mergetip.sh")
    assert sh.marked == [("t1", M1[:10]), ("t2", M2[:10])] and "left out" not in event


def test_a_rebuilt_batch_counts_only_its_final_build_contained_then_dropped():
    ts = tips((1, "lane6", R1), (2, "decomp", R2))
    out = (f"BATCH build on {R4}\nBATCH contained decomp {R2} in {M3}\nBATCH build on {R3}\n"
           f"BATCH dropped decomp {R2}: CONFLICT include/b.h (left out of the batch; it stays open)\n" + merged_lines(("lane6", R1, M1)))
    sh = Batch(list(reversed(ts)), [(0, out)])
    event, _ = am.step(sh, "mml", "bash tools/orch/mergetip.sh")
    assert sh.marked == [("t1", M1[:10])]                       # not closed at the abandoned scratch commit M3
    assert "tip t2 (decomp 222222222) left out: CONFLICT include/b.h" in event


def test_mergetip_a_rebuild_after_integration_moves_voids_the_first_builds_records(repo):
    r, fake, tmp = repo
    t1 = lane(r, "l1", "include/a.h", "#define A 2\n")
    init = git(r, "rev-parse", "HEAD").strip()
    (r / "include/b.h").write_text("#define B 9\n")
    git(r, "commit", "-qam", "b nine")                          # l2 (from init) conflicts with this one ...
    x = git(r, "rev-parse", "HEAD").strip()
    git(r, "checkout", "-q", "-b", "l2", init)
    (r / "include/b.h").write_text("#define B 2\n")
    git(r, "commit", "-qam", "l2")
    t2 = git(r, "rev-parse", "HEAD").strip()
    git(r, "checkout", "-q", "master")
    flag = tmp / "moved"                                        # ... until the first check's worker reverts it on the integration branch
    (fake / "make").write_text(f"#!/bin/sh\nunset GIT_DIR GIT_WORK_TREE GIT_INDEX_FILE\n[ -e '{flag}' ] && exit 0\ntouch '{flag}'\n"
                               f"exec git -C '{r}' revert --no-edit {x} >/dev/null\n")    # git revert has no -q
    res = mergetip(r, fake, tmp, "l1", t1, "one", "l2", t2, "two")
    assert res.returncode == 0, res.stdout + res.stderr
    builds = [i for i, x in enumerate(res.stdout.splitlines()) if x.startswith("BATCH build on ")]
    assert len(builds) == 2 and f"BATCH dropped l2 {t2}:" in "\n".join(res.stdout.splitlines()[:builds[1]])
    merged = batch_lines(res.stdout, "merged")
    assert am.batch_records(res.stdout) == {t1: ("merged", merged[0][5], None), t2: ("merged", merged[1][5], None)}
    assert subprocess.run(["git", "merge-base", "--is-ancestor", t2, "HEAD"], cwd=r).returncode == 0


# ---- m7-droptip20a: re-read tips before batch and before single-tip fallback after red batch -----------------------------------

def test_batch_skips_tip_dropped_before_start_and_batches_remaining():
    ts = tips((1, "lane6", R1), (2, "decomp", R2), (3, "lane3", R3))
    live = {"t1": {**ts[0], "state": "dropped", "status": "dropped"},
            "t2": {**ts[1], "state": "open", "status": "ready"},
            "t3": {**ts[2], "state": "open", "status": "ready"}}
    sh = Batch(ts, [(0, merged_lines(("decomp", R2, M2), ("lane3", R3, M3)))])
    sh.tip = lambda tid: live.get(tid)
    notes = []
    event, _ = am.step(sh, "mml", "m", note=notes.append)
    assert sh.ran == [["m", "decomp", R2, "task 2", "lane3", R3, "task 3"]]
    assert sh.marked == [("t2", M2[:10]), ("t3", M3[:10])]
    assert any("skipping tip t1" in n and "state is dropped" in n for n in notes)
    assert "AUTOMERGE batch merged 2 tips" in event


def test_batch_dropped_during_red_batch_is_skipped_in_single_fallback():
    """Exact 2026-12-25 15:27 t1308 scenario: t1308 is open when the batch starts, dropped while the batch runs,
    the batch fails (cancelled), and the single-tip fallback re-reads t1308, skips it, and merges the next tip."""
    t1308 = {"id": "t1308", "lane": "lane6", "rev": "288f2a5287ffb01d790bfd31e8ce69028f986b3c",
             "title": "Full names of keys and mouse buttons on the bindings page", "created": 1.0,
             "state": "open", "status": "ready"}
    t1309 = {"id": "t1309", "lane": "lane4", "rev": "3d3c546d282ada4041d12028283a60048083bf0d",
             "title": "Next ready tip", "created": 2.0, "state": "open", "status": "ready"}
    live = {"t1308": dict(t1308), "t1309": dict(t1309)}
    sh = Batch([t1308, t1309], [(1, "CHECK FAILED (MJS: 261225-144336-67a95a cancelled) in batch (nothing merged; see L)\n"),
                                (0, "merged lane4 as abc1234\n")])
    def merge_and_drop(argv):
        res = Batch.merge(sh, argv)
        if len(sh.ran) == 1:
            live["t1308"] = {**t1308, "state": "dropped", "status": "dropped"}
        return res
    sh.merge = merge_and_drop
    sh.tip = lambda tid: live.get(tid)
    notes = []
    event, _ = am.step(sh, "mml", "m", note=notes.append)
    assert len(sh.ran) == 2
    assert sh.ran[0] == ["m", "lane6", t1308["rev"], t1308["title"], "lane4", t1309["rev"], t1309["title"]]
    assert sh.ran[1] == ["m", "lane4", t1309["rev"], t1309["title"]]
    assert sh.marked == [("t1309", "abc1234")]
    assert "AUTOMERGE merged lane4" in event and "t1309" in event
    assert any("skipping tip t1308" in n and "state is dropped" in n for n in notes)


def test_batch_unreadable_tip_defers_whole_batch_to_next_poll():
    ts = tips((1, "lane6", R1), (2, "decomp", R2))
    live = {"t1": {**ts[0], "state": "open", "status": "ready"}, "t2": None}
    sh = Batch(ts, [(0, merged_lines(("lane6", R1, M1), ("decomp", R2, M2)))])
    sh.tip = lambda tid: live.get(tid)
    notes = []
    assert am.step(sh, "mml", "m", note=notes.append) is None
    assert not sh.ran and not sh.batch_failed
    assert any("t2" in n and "unreadable" in n for n in notes)
    # Next poll: t2 readable again -> batch merges both.
    live["t2"] = {**ts[1], "state": "open", "status": "ready"}
    event, _ = am.step(sh, "mml", "m", note=notes.append)
    assert sh.ran == [["m", "lane6", R1, "task 1", "decomp", R2, "task 2"]]
    assert "AUTOMERGE batch merged 2 tips" in event
