"""The permuter sweep's regression matrix (m7-checkhard2, retro 2026-11-20 proposal 1): a submit whose job id never came, shutdown with a job the
client retained as uncertain, and adoption, through the real entry point (`permute_sweep.main` with the fake client, `mjs` and /proc of
tests/test_permute_sweep.py). The sweep cases the permsweep1 reviews (r1, fix1-fix3) cited are tests of that file (CITED below; the test must
still exist). No real scheduler and no real signal (m7-checkhard2 r1 P6): the sweep's stop calls its own SIGTERM handler directly (fake_stop)
and its stop of a client writes a stop file the fake client polls. Synthetic data only."""
import importlib.util
import sys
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


tps = _load("test_permute_sweep", "tests/test_permute_sweep.py")
ps = tps.ps

# Review cases kept as their own tests (fixture-heavy) in the sweep's test file: each must still exist there.
CITED = {
    "permsweep1 r1 P1 (two ledgers share files)": ("test_permute_sweep", "test_two_ledgers_never_share_a_folder"),
    "permsweep1 r1 P2 (terminal job, partial package)": ("test_permute_sweep", "test_partial_package_of_an_ended_job_is_settled"),
    "permsweep1 r1 P2 (first fetch fails)": ("test_permute_sweep", "test_first_fetch_fails_the_job_is_kept"),
    "permsweep1 r1 P3 (restart before the pid record)": ("test_permute_sweep", "test_launch_interrupted_before_the_pid_record"),
    "permsweep1 r1 P4 (completed orphan at SIGTERM)": ("test_permute_sweep", "test_completed_orphan_at_sigterm_is_kept_for_collection"),
    "permsweep1fix P1 (unrelated process names the folder)": ("test_permute_sweep", "test_unrecorded_launch_recovery_signals_only_the_exact_launcher"),
    "permsweep1fix P2 (sweep side)": ("test_permute_sweep", "test_a_client_stopped_after_its_job_ended_keeps_the_row_for_collection"),
    "permsweep1fix P3 (legacy relative --workdir adoption)": ("test_permute_sweep", "test_adopts_a_live_client_from_a_dead_sweep"),
    "permsweep1fix P4 (unreadable status, collect tries)": ("test_permute_sweep", "test_unreadable_farm_status_counts_toward_the_collect_tries"),
    "permsweep1fix2 P1 (gate with other arguments)": ("test_permute_sweep", "test_unrecorded_launch_recovery_signals_only_the_exact_launcher"),
    "permsweep1fix2 P3 (sweep keeps the latest id)": ("test_permute_sweep", "test_a_kept_resubmitted_job_is_the_one_collected"),
    "permsweep1fix2 P4 (adopted identity)": ("test_permute_sweep", "test_an_adopted_client_is_known_by_its_identity_not_its_pid"),
    "permsweep1fix2 P4 (reused pid)": ("test_permute_sweep", "test_a_reused_pid_is_never_signalled"),
}


@pytest.mark.parametrize("review", sorted(CITED))
def test_cited_review_cases_keep_their_tests(review):
    mod, name = CITED[review]
    assert callable(getattr(sys.modules[mod], name, None)), review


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
    '    if mode == "kept-slow":',
    '    if mode == "key-kept":\n'
    '        print(f"permute_farm: interrupted while submitting attempt 1; key mml-pm-x-a1 cannot be resolved: the run folder stays", file=sys.stderr)\n'
    '        print("permute_farm: interrupted; the submit of key mml-pm-x-a1 is unconfirmed: its run folder is kept; not cancelled; exit 2", file=sys.stderr)\n'
    '        sys.exit(2)\n'
    '    if mode == "kept-slow":')
assert CLIENT.count("key-kept") == 3 and CLIENT.count('(work / "stop").exists()') == 1

# The fake scheduler, plus `ls -a --json` from cfg["records"] (a key resolves to its job there).
MJS = tps.FAKE_MJS.replace(
    'if a[0] == "status":',
    'if a[0] == "ls":\n'
    '    if cfg.get("lsfail"):\n'
    '        print("mjs: scheduler offline", file=sys.stderr); sys.exit(5)\n'
    '    print(json.dumps(cfg.get("records", []))); sys.exit(0)\n'
    'if a[0] == "status":')


def fake_stop(env):
    """A stop without a real signal (m7-checkhard2 r1 P6; tps.fake_signals), once the client has started its wait: `job` in its events (for a
    client that gets no job id, the moment before it announces its key)."""
    tps.stop_soon(env, env.submitted())


@pytest.fixture
def senv(tmp_path, monkeypatch):
    e = tps.Env(tmp_path, monkeypatch)
    (e.bin / "client.py").write_text(CLIENT)
    (e.bin / "mjs").write_text(MJS)
    assert MJS != tps.FAKE_MJS
    e.rundir = tmp_path / "remote-run"
    e.rundir.mkdir()
    return e


def test_a_kept_job_with_an_unreadable_status_is_never_cancelled_at_shutdown(senv, monkeypatch):
    """permsweep1fix3 P2: the client kept its run folder (`kept for --collect`) and the sweep's own status read fails: zero cancels, the row
    keeps its job and the reason, and the next run collects it."""
    senv.write_pool("main:func_A")
    senv.cfg(modes={"func_A": "kept-slow"}, statusfail=["jx0000a"])
    fake_stop(senv)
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
    fake_stop(senv)
    assert senv.run() == 130
    assert senv.cancels() == [] and senv.rows()["main:func_A#1"]["state"] == "running"


def _records(senv, job="jkey0001"):
    return [{"id": job, "key": "mml-pm-x-a1", "argv": ["permute", str(senv.rundir)], "state": "done", "active": False}]


def test_an_unconfirmed_submit_key_is_resolved_and_collected_on_the_next_run(senv, monkeypatch):
    """permsweep1fix3 P1, ledger side: the client was stopped during its submit and could not resolve its key. The row keeps the key (no job
    id yet), nothing is cancelled, and the next run resolves the key from the farm's records and collects that job."""
    senv.write_pool("main:func_A")
    senv.cfg(modes={"func_A": "key-kept"}, rundir=str(senv.rundir))
    fake_stop(senv)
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
    t = tps.guard(senv, 15)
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
