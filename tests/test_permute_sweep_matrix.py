"""The permuter sweep's regression matrix (m7-checkhard2, retro 2026-11-20 proposal 1): submit and acknowledgement loss, shutdown with a job the
client retained as uncertain, unknown terminal states and adoption, through the real entry points (`permute_farm.main` against the fake ssh/farm
of tests/test_permute_farm.py; `permute_sweep.main` with the fake client, ssh, farm and /proc of tests/test_permute_sweep.py). Every bad input the
permsweep1 reviews (r1, fix1-fix3) cited has its own case: here, or as its own test in those files (CITED below; the test must still exist).
No real farm and no real signal (m7-checkhard2 r1 P6): the client-side signals are flags set inside fakes; the sweep's stop calls its own
SIGTERM handler directly (fake_stop) and its stop of a client writes a stop file the fake client polls. Synthetic data only."""
import importlib.util
import json
import re
import signal
import sys
import threading
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]


def _load(name, rel):
    if name in sys.modules:
        return sys.modules[name]
    spec = importlib.util.spec_from_file_location(name, ROOT / rel)
    mod = importlib.util.module_from_spec(spec)
    sys.modules[name] = mod
    spec.loader.exec_module(mod)
    return mod


tpf = _load("test_permute_farm", "tests/test_permute_farm.py")
tps = _load("test_permute_sweep", "tests/test_permute_sweep.py")
pf, ff, ps = tpf.pf, tpf.ff, tps.ps

# The six carried gaps (carried-findings.md, the swfix and t163 rows): the sweep's three, fixed in m7-checkhard2 (their cases below were xfail
# strict in the matrix commit).
G4 = "permsweep1fix3-P1"    # an accepted submit can lose its job id
G5 = "permsweep1fix3-P2"    # shutdown cancels a job the client retained as uncertain
G6 = "permsweep1fix3-P3"    # an unrecognized final state authorizes deletion


def gap(g):
    return pytest.mark.xfail(strict=True, reason=f"carried gap {g} (m7-checkhard2)")


# Review cases kept as their own tests (fixture-heavy) in the sweep and farm test files: each must still exist there.
CITED = {
    "permsweep1 r1 P1 (two ledgers share files)": ("test_permute_sweep", "test_two_ledgers_never_share_a_folder"),
    "permsweep1 r1 P2 (terminal job, partial package)": ("test_permute_sweep", "test_partial_package_of_an_ended_job_is_settled"),
    "permsweep1 r1 P2 (first fetch fails)": ("test_permute_sweep", "test_first_fetch_fails_the_job_is_kept"),
    "permsweep1 r1 P3 (restart before the pid record)": ("test_permute_sweep", "test_launch_interrupted_before_the_pid_record"),
    "permsweep1 r1 P4 (completed orphan at SIGTERM)": ("test_permute_sweep", "test_completed_orphan_at_sigterm_is_kept_for_collection"),
    "permsweep1 r1 P5 (relative workdir)": ("test_permute_farm", "test_a_relative_workdir_reaches_prepare_absolute"),
    "permsweep1fix P1 (unrelated process names the folder)": ("test_permute_sweep", "test_unrecorded_launch_recovery_signals_only_the_exact_launcher"),
    "permsweep1fix P2 (live client, job done, fetch cut)": ("test_permute_farm", "test_a_signal_after_the_job_ended_done_keeps_its_result"),
    "permsweep1fix P2 (sweep side)": ("test_permute_sweep", "test_a_client_stopped_after_its_job_ended_keeps_the_row_for_collection"),
    "permsweep1fix P3 (legacy relative --workdir adoption)": ("test_permute_sweep", "test_adopts_a_live_client_from_a_dead_sweep"),
    "permsweep1fix P4 (unreadable status, collect tries)": ("test_permute_sweep", "test_unreadable_farm_status_counts_toward_the_collect_tries"),
    "permsweep1fix2 P1 (gate with other arguments)": ("test_permute_sweep", "test_unrecorded_launch_recovery_signals_only_the_exact_launcher"),
    "permsweep1fix2 P2 (done between rescue and cleanup)": ("test_permute_farm", "test_a_job_that_ends_done_between_the_rescue_and_the_cleanup_keeps_its_result"),
    "permsweep1fix2 P2 (final state unreadable)": ("test_permute_farm", "test_a_job_whose_final_state_cannot_be_read_after_the_signal_keeps_its_folder"),
    "permsweep1fix2 P3 (signal during note_job)": ("test_permute_farm", "test_a_signal_during_the_job_note_still_prints_the_job_id"),
    "permsweep1fix2 P3 (sweep keeps the latest id)": ("test_permute_sweep", "test_a_kept_resubmitted_job_is_the_one_collected"),
    "permsweep1fix2 P4 (adopted identity)": ("test_permute_sweep", "test_an_adopted_client_is_known_by_its_identity_not_its_pid"),
    "permsweep1fix2 P4 (reused pid)": ("test_permute_sweep", "test_a_reused_pid_is_never_signalled"),
}


@pytest.mark.parametrize("review", sorted(CITED))
def test_cited_review_cases_keep_their_tests(review):
    mod, name = CITED[review]
    assert callable(getattr(sys.modules[mod], name, None)), review


# --- permute_farm: the submit's reply lost after the farm accepted it ---------------------------------------------------------------------

@pytest.fixture
def fenv(tmp_path, monkeypatch):
    return tpf.Env(tmp_path, monkeypatch)


KEY_ATTEMPT = re.compile(r"--key \S*-a(\d+)\b")


def cut_submit_reply(monkeypatch, attempt):
    """The `farm run -d` of `attempt` reaches the farm (the job is queued, and with the fake farm's defaults runs to its end at once), then the
    signal arrives before the reply: the client sees Cancelled instead of the job id."""
    real = ff.Remote.farm

    def farm(self, cwd, args, **kw):
        got = real(self, cwd, args, **kw)
        m = KEY_ATTEMPT.search(args)
        if args.startswith("run -d") and m and int(m.group(1)) == attempt:
            self.sig.num = signal.SIGTERM
            raise ff.Cancelled()
        return got
    monkeypatch.setattr(ff.Remote, "farm", farm)


@pytest.mark.parametrize("attempt", [
    pytest.param(1, id="first-attempt"),
    pytest.param(2, id="retry"),
])
def test_an_accepted_submit_whose_reply_is_cut_keeps_its_job_and_result(fenv, capsys, monkeypatch, attempt):
    """permsweep1fix3 P1: the job id is resolved from the attempt's key (announced before the submit) and published; the job that ended done
    is fetched as by any rescue, never deleted with its run folder."""
    fenv.cfg(scores=[0], lost=attempt == 2)
    cut_submit_reply(monkeypatch, attempt)
    assert fenv.run() == 0
    err, out = capsys.readouterr()[::-1]
    jobs = fenv.st()["jobs"]
    job = jobs[attempt - 1]["id"]
    assert jobs[attempt - 1]["state"] == "done" and fenv.st()["cancels"] == []
    assert re.search(rf"permute_farm: submitting attempt {attempt} as key \S+-a{attempt}\S* in \S+", err), err
    line = f"permute_farm: job {job} submitted" if attempt == 1 else f"permute_farm: resubmitted once: job {job},"
    assert line in err and "permuter score 0" in out, err


def test_an_accepted_submit_of_an_active_job_publishes_its_id_before_the_cancel(fenv, capsys, monkeypatch):
    fenv.cfg(hold=True)
    cut_submit_reply(monkeypatch, 1)
    assert fenv.run() == 130
    err = capsys.readouterr().err
    job = fenv.st()["jobs"][0]["id"]
    assert f"permute_farm: job {job} submitted" in err and "permute_farm: cancelled" in err
    assert fenv.st()["cancels"] == [job] and list(fenv.runs.iterdir()) == []


def test_an_unresolved_submit_key_keeps_the_run_folder_and_names_the_key(fenv, capsys, monkeypatch):
    """The key cannot be resolved (the farm's records cannot be read after the cut reply): nothing is deleted, the exit names the key."""
    fenv.cfg(scores=[0])
    cut_submit_reply(monkeypatch, 1)
    real = ff.Remote.records

    def records(self, cwd, prefix, active=False, ids=()):
        if self.sig.num and not active:
            raise ff.FarmError("farm: redis timeout")
        return real(self, cwd, prefix, active=active, ids=ids)
    monkeypatch.setattr(ff.Remote, "records", records)
    assert fenv.run() == 2
    err = capsys.readouterr().err
    key = re.search(r"submitting attempt 1 as key (\S+) in", err).group(1)
    assert f"key {key}" in err.split("submitting attempt 1", 1)[1] and "kept" in err and "permute_farm: cancelled" not in err
    (run,) = list(fenv.runs.iterdir())
    assert (run / "pkg/job.txt").exists()


def test_a_submit_cut_before_the_farm_saw_it_is_still_a_clean_cancel(fenv, capsys, monkeypatch):
    """Control: the signal arrives before `farm run` reaches the farm (no record under the key): no job, the run folder goes, `cancelled`."""
    real = ff.Remote.farm

    def farm(self, cwd, args, **kw):
        if args.startswith("run -d"):
            self.sig.num = signal.SIGTERM
            raise ff.Cancelled()
        return real(self, cwd, args, **kw)
    monkeypatch.setattr(ff.Remote, "farm", farm)
    rc = fenv.run()
    err = capsys.readouterr().err
    assert fenv.st()["jobs"] == [] and fenv.st()["cancels"] == []
    assert rc in (130, 2) and "submitted" not in err.replace("submitting", "")


# --- permute_farm: the final state after a signal -----------------------------------------------------------------------------------------

def final_state_reads(monkeypatch, state, active):
    """SIGTERM while the job runs; every record read after the first (the rescue's) returns `state`."""
    orig_wait, orig_record, reads = pf.Run.wait, pf.Run.record, []

    def wait(self, job):
        self.rem.sig.num = signal.SIGTERM
        return orig_wait(self, job)

    def record(self, job):
        reads.append(job)
        rec = orig_record(self, job)
        return dict(rec, state=state, active=active) if len(reads) >= 2 else rec
    monkeypatch.setattr(pf.Run, "wait", wait)
    monkeypatch.setattr(pf.Run, "record", record)


@pytest.mark.parametrize("state, active", [
    pytest.param("paused", False, id="unknown-inactive"),
    pytest.param("paused", True, id="unknown-active"),
    pytest.param("failed", True, id="terminal-but-active"),
])
def test_an_unrecognized_final_state_keeps_the_run_folder(fenv, capsys, monkeypatch, state, active):
    """permsweep1fix3 P3: only a recognized terminal state (cancelled, failed, lost) with no active flag lets the cleanup delete."""
    fenv.cfg(hold=True)
    final_state_reads(monkeypatch, state, active)
    assert fenv.run() == 2
    err = capsys.readouterr().err
    assert state in err and "run folder is kept" in err and "permute_farm: cancelled" not in err
    assert len(list(fenv.runs.iterdir())) == 1


@pytest.mark.parametrize("state", ["cancelled", "failed", "lost"])
def test_a_recognized_terminal_final_state_lets_the_cleanup_delete(fenv, capsys, monkeypatch, state):
    fenv.cfg(hold=True)
    final_state_reads(monkeypatch, state, False)
    assert fenv.run() == 130
    assert "permute_farm: cancelled" in capsys.readouterr().err
    assert list(fenv.runs.iterdir()) == []


# --- permute_sweep: the ledger side -------------------------------------------------------------------------------------------------------

# The fake client, plus two modes: `key-kept` announces its submit key and is cut before any job id (it keeps its run folder and names the
# key: permute_farm's unresolved submit), `key-dead` announces it and dies without an end line (a client killed during the submit).
CLIENT = tps.FAKE_CLIENT.replace(
    'print(f"permute_farm: job {job} submitted (8 cores, 1G, 60 s); waiting", file=sys.stderr, flush=True)',
    'rundir = cfg.get("rundir", "/nowhere")\n'
    'if mode in ("key-kept", "key-dead"):\n'
    '    print(f"permute_farm: submitting attempt 1 as key mml-pm-x-a1 in {rundir}", file=sys.stderr, flush=True)\n'
    '    if mode == "key-dead":\n'
    '        sys.exit(9)\n'
    'else:\n'
    '    print(f"permute_farm: job {job} submitted (8 cores, 1G, 60 s); waiting", file=sys.stderr, flush=True)').replace(
    '"kept-slow", "kept-resub")', '"kept-slow", "kept-resub", "key-kept")').replace(
    '    if stop:\n        break', '    if (work / "stop").exists():\n        stop.append(1)\n    if stop:\n        break').replace(
    '    if mode == "kept-slow":',
    '    if mode == "key-kept":\n'
    '        print(f"permute_farm: interrupted while submitting attempt 1; key mml-pm-x-a1 cannot be resolved: the run folder stays", file=sys.stderr)\n'
    '        print("permute_farm: interrupted; the submit of key mml-pm-x-a1 is unconfirmed: its run folder is kept; not cancelled; exit 2", file=sys.stderr)\n'
    '        sys.exit(2)\n'
    '    if mode == "kept-slow":')
assert CLIENT.count("key-kept") == 3 and CLIENT.count('(work / "stop").exists()') == 1

# The fake farm, plus `ls -a --json` from cfg["records"] (a key resolves to its job there).
FARM = tps.FAKE_FARM.replace(
    'if a[0] == "status":',
    'if a[0] == "ls":\n'
    '    if cfg.get("lsfail"):\n'
    '        print("farm: redis timeout", file=sys.stderr); sys.exit(5)\n'
    '    print(json.dumps(cfg.get("records", []))); sys.exit(0)\n'
    'if a[0] == "status":')


def fake_stop(monkeypatch, after=1.0):
    """A stop without a real signal (m7-checkhard2 r1 P6): main() installs the sweep's handler through a fake `signal.signal` that records it
    (nothing reaches the process's signal table), a timer calls that handler directly after `after` s, and the sweep's stop of a client
    (Client.term) touches `stop` in the client's work folder, which the fake client polls. Any real signal send fails the test."""
    handlers = {}

    def install(num, handler):
        old = handlers.get(num, signal.SIG_DFL)
        handlers[num] = handler
        return old

    def forbid(*a, **kw):
        raise AssertionError(f"a real signal was sent: {a}")
    monkeypatch.setattr(ps.signal, "signal", install)
    monkeypatch.setattr(ps.subprocess.Popen, "send_signal", forbid)
    monkeypatch.setattr(ps, "signal_pinned", forbid)
    monkeypatch.setattr(ps.Client, "term", lambda self: (Path(self.work) / "stop").touch())
    threading.Timer(after, lambda: handlers[signal.SIGTERM](signal.SIGTERM, None)).start()


@pytest.fixture
def senv(tmp_path, monkeypatch):
    e = tps.Env(tmp_path, monkeypatch)
    (e.bin / "client.py").write_text(CLIENT)
    (e.bin / "farm").write_text(FARM)
    e.rundir = tmp_path / "remote-run"
    e.rundir.mkdir()
    return e


def test_a_kept_job_with_an_unreadable_status_is_never_cancelled_at_shutdown(senv, monkeypatch):
    """permsweep1fix3 P2: the client kept its run folder (`kept for --collect`) and the sweep's own status read fails: zero cancels, the row
    keeps its job and the reason, and the next run collects it."""
    senv.write_pool("main:func_A")
    senv.cfg(modes={"func_A": "kept-slow"}, statusfail=["jx0000a"])
    fake_stop(monkeypatch, 1.0)
    assert senv.run() == 130
    r = senv.rows()["main:func_A#1"]
    assert senv.cancels() == []
    assert r["state"] == "running" and r["job"] == "jx0000a" and "kept" in r["note"]
    senv.cfg(modes={}, collect={"jx0000a": "hit"}, statusfail=["jx0000a"])
    assert senv.run() == 0
    r = senv.rows()["main:func_A#1"]
    assert r["state"] == "done" and r["score"] == "0" and len(senv.launches()) == 1


def test_a_kept_job_with_a_readable_done_status_is_kept_too(senv, monkeypatch):
    """Control (permsweep1fix2 P2's shape): status readable and `done`: kept, collected on the next run."""
    senv.write_pool("main:func_A")
    senv.cfg(modes={"func_A": "kept-slow"}, farmstate={"jx0000a": "done"})
    fake_stop(monkeypatch, 1.0)
    assert senv.run() == 130
    assert senv.cancels() == [] and senv.rows()["main:func_A#1"]["state"] == "running"


def _records(senv, job="jkey0001"):
    return [{"id": job, "key": "mml-pm-x-a1", "cwd": str(senv.rundir), "state": "done", "active": False}]


def test_an_unconfirmed_submit_key_is_resolved_and_collected_on_the_next_run(senv, monkeypatch):
    """permsweep1fix3 P1, ledger side: the client was stopped during its submit and could not resolve its key. The row keeps the key (no job
    id yet), nothing is cancelled, and the next run resolves the key from the farm's records and collects that job."""
    senv.write_pool("main:func_A")
    senv.cfg(modes={"func_A": "key-kept"}, rundir=str(senv.rundir))
    fake_stop(monkeypatch, 1.0)
    assert senv.run() == 130
    r = senv.rows()["main:func_A#1"]
    assert r["state"] == "running" and r["job"] == "" and "mml-pm-x-a1" in r["key"] and senv.cancels() == []
    senv.cfg(modes={}, collect={"jkey0001": "hit"}, records=_records(senv))
    assert senv.run() == 0
    r = senv.rows()["main:func_A#1"]
    assert r["state"] == "done" and r["job"] == "jkey0001" and r["key"] == "" and len(senv.launches()) == 1


def test_a_client_that_died_in_its_submit_has_its_key_resolved(senv):
    """A client killed during its submit (a key, no job id, no end line): the row is not failed and run again (a job may exist under the
    key): the key is resolved and collected, no second launch."""
    senv.write_pool("main:func_A")
    senv.cfg(modes={"func_A": "key-dead"}, rundir=str(senv.rundir), records=_records(senv), collect={"jkey0001": "hit"})
    assert senv.run() == 0
    r = senv.rows()["main:func_A#1"]
    assert r["state"] == "done" and r["job"] == "jkey0001" and len(senv.launches()) == 1


def test_an_adopted_row_whose_client_died_in_its_submit_resolves_the_key(senv, monkeypatch):
    """Adoption: a dead sweep left the row `running` with a recorded pid that is gone (an empty fake /proc) and a log that ends at the submit
    key: adopt() settles it from the log, resolves the key from the farm's records and collects that job; nothing is launched."""
    monkeypatch.setattr(ps, "PROC", senv.tmp / "proc")
    (senv.tmp / "proc").mkdir()
    w = senv.tmp / "work" / "old-attempt"
    w.mkdir(parents=True)
    (w / "go").touch()
    (w / "client.log").write_text(f"permute: func_A (main/game): permuter directory {w}\n"
                                  f"permute_farm: submitting attempt 1 as key mml-pm-x-a1 in {senv.rundir}\n")
    senv.write_pool("main:func_A")
    led = ps.Ledger(senv.ledger)
    r = {k: "" for k in ps.FIELDS}
    r.update(row="main:func_A#1", unit="main", func="func_A", seed="1", objunit="main/game", state="running", pid="4242", attempts="1",
             work=str(w))
    led.rows[r["row"]] = r
    led.save()
    senv.cfg(modes={}, records=_records(senv), collect={"jkey0001": "hit"})
    assert senv.run() == 0
    r = senv.rows()["main:func_A#1"]
    assert r["state"] == "done" and r["job"] == "jkey0001" and senv.launches() == [] and senv.cancels() == []


def test_an_unresolvable_key_stays_running_after_the_collect_tries(senv):
    """The farm's records cannot be read: the key stays, the row stays `running` after --collect-tries inconclusive answers, nothing runs twice."""
    senv.write_pool("main:func_A")
    senv.cfg(modes={"func_A": "key-dead"}, rundir=str(senv.rundir), lsfail=True)
    t = tps.guard(15)
    try:
        assert senv.run("--collect-tries", "2") == 2
    finally:
        t.cancel()
    r = senv.rows()["main:func_A#1"]
    assert r["state"] == "running" and "mml-pm-x-a1" in r["key"] and "inconclusive 2 times" in r["note"] and len(senv.launches()) == 1


def test_a_submit_key_followed_by_its_job_id_is_settled_as_before(senv):
    """Control: the key line, then the job id (the normal order): the key is no longer pending and the row ends as any other."""
    senv.write_pool("main:func_A")
    text = CLIENT.replace('if mode in ("key-kept", "key-dead"):', 'if mode == "hit":\n'
                          '    print(f"permute_farm: submitting attempt 1 as key mml-pm-x-a1 in {rundir}", file=sys.stderr, flush=True)\n'
                          'if mode in ("key-kept", "key-dead"):')
    (senv.bin / "client.py").write_text(text)
    senv.cfg(modes={"func_A": "hit"}, rundir=str(senv.rundir))
    assert senv.run() == 0
    r = senv.rows()["main:func_A#1"]
    assert r["state"] == "done" and r["score"] == "0" and r["job"].startswith("jx") and r.get("key", "") == ""


def test_an_unresolved_submit_key_of_an_active_job_is_never_cancelled(fenv, capsys, monkeypatch):
    """m7-checkhard2 r1 P1: the exact-key lookup fails after the cut reply, but the cleanup's active listing succeeds and shows the job
    (still active): ownership of the submit is unconfirmed, so nothing is cancelled, the run folder and the version references stay, and the
    exit names the key."""
    fenv.cfg(node_all=True, hold=True)
    cut_submit_reply(monkeypatch, 1)
    real = ff.Remote.records

    def records(self, cwd, prefix, active=False, ids=()):
        if self.sig.num and not active:
            raise ff.FarmError("farm: redis timeout")
        return real(self, cwd, prefix, active=active, ids=ids)
    monkeypatch.setattr(ff.Remote, "records", records)
    assert fenv.run(*fenv.node_args()) == 2
    err = capsys.readouterr().err
    assert fenv.st()["cancels"] == [], err
    assert "is unconfirmed" in err and "permute_farm: cancelled" not in err
    assert len(list(fenv.runs.iterdir())) == 1
    refs = fenv.node_tool.parent / f".{fenv.node_tool.name}-refs"
    assert [p for p in refs.iterdir() if p.name != ".lock"], "the run's version reference was removed"


def test_a_retry_resolved_by_its_key_survives_the_log_replay_on_restart(senv, monkeypatch):
    """m7-checkhard2 r1 P2: an earlier run resolved the retry's key (attempt 2) to its job and saved that id; the collect stayed inconclusive.
    On restart the client log still ends at the retry's key, and the farm's listing no longer shows the retry (capped), while the collect by
    id works: the log replay keeps the resolved id (never the first attempt's, never the key again) and that job is collected."""
    monkeypatch.setattr(ps, "PROC", senv.tmp / "proc")
    (senv.tmp / "proc").mkdir()
    w = senv.tmp / "work" / "old-attempt"
    w.mkdir(parents=True)
    (w / "go").touch()
    (w / "client.log").write_text(f"permute: func_A (main/game): permuter directory {w}\n"
                                  f"permute_farm: submitting attempt 1 as key mml-pm-x-a1 in {senv.rundir}\n"
                                  "permute_farm: job jfirst01 submitted (8 cores, 1G, 60 s); waiting\n"
                                  f"permute_farm: submitting attempt 2 as key mml-pm-x-a2 in {senv.rundir}\n")
    senv.write_pool("main:func_A")
    led = ps.Ledger(senv.ledger)
    r = {k: "" for k in ps.FIELDS}
    r.update(row="main:func_A#1", unit="main", func="func_A", seed="1", objunit="main/game", state="running", pid="4242", attempts="1",
             work=str(w), job="jretry02", jobs="jfirst01 jretry02", note="job jretry02 found by its submit key mml-pm-x-a2")
    led.rows[r["row"]] = r
    led.save()
    senv.cfg(modes={}, records=[], collect={"jretry02": "hit"})
    assert senv.run() == 0
    r = senv.rows()["main:func_A#1"]
    assert r["state"] == "done" and r["job"] == "jretry02" and r["key"] == "" and senv.launches() == [] and senv.cancels() == []
