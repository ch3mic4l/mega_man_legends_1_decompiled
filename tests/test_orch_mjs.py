"""Integration checks at the public shell entry points using a synthetic, isolated MJS worker."""
import json
import os
import subprocess
import importlib.util
import io
import json
from pathlib import Path

import pytest

from orch_mjs import NO_HOST, OUTAGE, records
from test_orch_mergetests import repo as parts_repo, parts_setup, REAL_PYTEST, mergetip, lane as parts_lane
from test_orch_gate_rev import repo, sh  # noqa: F401  (shared synthetic integration checkout)


@pytest.fixture
def receipt_runner(tmp_path, monkeypatch):
    """Exercise receipt collection without a real scheduler or build process."""
    spec = importlib.util.spec_from_file_location('receipt_mjs_job',
                                                Path(__file__).resolve().parents[1] / 'tools/orch/mjs_job.py')
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    monkeypatch.chdir(tmp_path)
    state = {'jobs': {}, 'submits': 0, 'fail_logs': False, 'commands': []}
    rev = 'a' * 40

    def call(argv, **kwargs):
        if argv[:2] == ['mjs', 'status']:
            return subprocess.CompletedProcess(argv, 0, json.dumps(state['jobs'].get(argv[2])))
        if argv[:2] == ['mjs', 'logs']:
            if state['fail_logs']:
                raise subprocess.TimeoutExpired(argv, 120)
            kwargs['stdout'].write(f'mergetests: no test to run (1 changed paths, 0 selected)\norch-mjs {rev} PASS\n')
        elif '--key' in argv:
            state['submits'] += 1
            state['commands'].append(argv)
            key = argv[argv.index('--key') + 1]
            job = '261203-000000-abcdef'
            state['jobs'][job] = dict(id=job, key=key, state='done', active=False, exit=0)
            return subprocess.CompletedProcess(argv, 0, job + '\n')
        return subprocess.CompletedProcess(argv, 0, '')

    monkeypatch.setattr(module, 'call', call)
    monkeypatch.setattr(module, 'probe', lambda: 0)
    monkeypatch.setattr(module.time, 'sleep', lambda _s: None)
    # Submission now uses the shared timeout helper instead of module.call.
    # Keep these receipt controls entirely inside the synthetic scheduler.
    monkeypatch.setattr(module, 'submit',
                        lambda argv, key, **kwargs: call(argv, **kwargs))

    def run(mode='gate', args=None):
        log = io.StringIO()
        code = module.run(mode, 'example', rev, str(tmp_path), tmp_path / 'result', log,
                          args if args is not None else ['0'])
        return code, log.getvalue()

    return tmp_path, state, run


def test_merge_receipt_requires_the_exact_demotion_allow_list(receipt_runner):
    root, state, run = receipt_runner
    assert run('merge', ['0', 'base', 'tip', 'Foo_bar'])[0] == 0
    assert run('merge', ['0', 'base', 'tip', 'Foo_bar'])[0] == 0
    assert state['submits'] == 1
    receipt, = (root / '.team/orch/mjs-verdicts').glob('*.json')
    assert json.loads(receipt.read_text())['worker_args'] == ['0', 'base', 'tip', 'Foo_bar']
    code, log = run('merge', ['0', 'base', 'tip', ''])
    assert code == 1 and 'reused validated PASS' not in log
    assert 'does not prove the requested check' in (root / 'result').read_text()


@pytest.mark.parametrize('mode,args', [('merge', ['0', 'base', 'tip', '']), ('gate', ['0'])])
def test_mergeprio1_merge_and_gate_submit_at_priority_50(receipt_runner, mode, args):
    root, state, run = receipt_runner
    assert run(mode, args)[0] == 0
    command, = state['commands']
    options = command[:command.index('--')]
    assert options.count('--priority') == 1 and options[options.index('--priority') + 1] == '50'


def test_log_timeout_keeps_snapshot_until_verdict_is_collected(receipt_runner):
    root, state, run = receipt_runner
    times = root / '.team/orch/pytest-times.tsv'
    times.parent.mkdir(parents=True)
    times.write_text('tests/test_example.py\t5\n')
    state['fail_logs'] = True
    assert run()[0] == 1
    snapshot, = (root / '.team/orch/mjs-inputs').glob('*.json')
    original = snapshot.read_bytes()
    times.write_text('tests/test_example.py\t99\n')
    # The retried submit must carry the original timing input, even after a terminal status.
    assert run()[0] == 1 and snapshot.read_bytes() == original
    state['fail_logs'] = False
    assert run()[0] == 0
    assert state['commands'][0] == state['commands'][1] == state['commands'][2]
    assert not snapshot.exists()


def test_pruned_job_receipt_is_discarded_and_submitted_again(receipt_runner):
    root, state, run = receipt_runner
    assert run()[0] == 0
    state['jobs'].clear()
    code, log = run()
    assert code == 0 and state['submits'] == 2
    assert 'reused validated PASS' not in log
    assert len(list((root / '.team/orch/mjs-verdicts').glob('*.json'))) == 1


def lane(root):
    sh(root, "checkout", "-qb", "lane")
    (root / "feature").write_text("from the lane\n")
    sh(root, "add", "feature")
    sh(root, "commit", "-qm", "feature")
    tip = sh(root, "rev-parse", "HEAD")
    sh(root, "checkout", "-q", "master")
    return tip


def test_green_fast_forwards_to_the_exact_checked_merge(repo):
    root, run = repo
    base = sh(root, "rev-parse", "HEAD")
    tip = lane(root)
    result, cmds = run("mergetip.sh", "lane", tip, "feature")
    assert result.returncode == 0, result.stdout + result.stderr
    job, = records()
    assert job["rev"] == sh(root, "rev-parse", "HEAD")
    assert sh(root, "show", "-s", "--format=%P", "HEAD").split() == [base, tip]
    assert job["key"] == "mml-merge-lane-" + job["rev"][:12] and "--game-data" in job["options"]
    assert job["command"][3:7] == [job["rev"], "0", base, tip]
    assert all(arg in job["options"] for arg in ("-c", "-m", "-t", "--priority"))
    assert "make check" in cmds and "make pc" in cmds
    assert job["id"] in (root / ".team/orch/merge.log").read_text()
    assert not list((root / '.team/orch/mjs-inputs').glob('*.json'))
    assert sh(root, "worktree", "list", "--porcelain").count("worktree ") == 1


@pytest.mark.parametrize("delayed_replies", [1, 2], ids=["reattach", "submit-timeout"])
def test_merge_submit_timeout_after_the_scheduler_accepts(repo, tmp_path, delayed_replies):
    root, run = repo
    base = sh(root, "rev-parse", "HEAD")
    tip = lane(root)
    attempts = tmp_path / "submit-attempts.jsonl"
    runner = tmp_path / "delayed_submit.py"
    # The timeout of a submit begins when the fake scheduler has accepted the job and delays its reply (the mark): every python the
    # script starts takes `subprocess.run` of this runner from tests/ready_clock.py.
    slow, site = tmp_path / "slow", tmp_path / "site"
    site.mkdir()
    (site / "sitecustomize.py").write_text(f"""\
import subprocess
import sys
sys.path.append({str(Path(__file__).resolve().parent)!r})
import ready_clock
real = subprocess.run

def run(args, *a, **kw):
    if {str(runner)!r} in args and kw.get("timeout"):
        return ready_clock.run(args, mark={str(slow)!r}, **kw)
    return real(args, *a, **kw)
subprocess.run = run
""")
    runner.write_text(f"""\
import json
from pathlib import Path
import subprocess
import sys
import time

reply = subprocess.check_output([sys.executable, {os.environ["MML_ORCH_MJS_RUN"]!r}, *sys.argv[1:]], text=True)
attempts = Path({str(attempts)!r})
with attempts.open("a") as stream:
    print(json.dumps([sys.argv[1:], reply.strip()]), file=stream)
if len(attempts.read_text().splitlines()) <= {delayed_replies}:
    Path({str(slow)!r}).touch()
    time.sleep(600)
print(reply, end="")
""")
    result, cmds = run("mergetip.sh", "lane", tip, "feature",
                       MML_ORCH_MJS_RUN=str(runner), MML_MJS_SUBMIT_TIMEOUT="1", PYTHONPATH=str(site))
    assert attempts.is_file(), result.stdout + result.stderr
    (first, first_id), (second, second_id) = [json.loads(line) for line in attempts.read_text().splitlines()]
    job, = records()
    key = "mml-merge-lane-" + job["rev"][:12]
    assert first == second
    assert first_id == second_id == job["id"]
    assert first[first.index("--key") + 1] == job["key"] == key
    if delayed_replies == 1:
        assert result.returncode == 0, result.stdout + result.stderr
        assert job["state"] == "done" and sh(root, "rev-parse", "HEAD") == job["rev"]
        assert job["id"] in (root / ".team/orch/merge.log").read_text()
    else:
        assert result.returncode == 4 and "MJS NOT NOW" in result.stdout
        assert f"submission timed out twice (1 s each, MML_MJS_SUBMIT_TIMEOUT); retain key {key}" in result.stdout
        assert job["state"] == "queued" and not cmds
        assert sh(root, "rev-parse", "HEAD") == base
        again, _ = run("mergetip.sh", "lane", tip, "feature")
        final, = records()
        assert again.returncode == 0 and final["id"] == job["id"] and final["state"] == "done"


@pytest.mark.parametrize("script", ["mergetip.sh", "gate.sh"])
def test_refused_submission_never_builds_on_the_host(repo, script):
    root, run = repo
    tip = lane(root)
    before = sh(root, "rev-parse", "HEAD")
    args = ["lane", tip, "feature"] if script == "mergetip.sh" else ["7"]
    result, cmds = run(script, *args, FAKE_REFUSE=OUTAGE, FAKE_DOWN="1")
    assert sh(root, "rev-parse", "HEAD") == before and not (root / ".git/MERGE_HEAD").exists()
    assert not any(cmd.startswith(("make ", "ninja ", "python configure.py", "gate_pytest")) for cmd in cmds)
    assert records() == []
    if script == "mergetip.sh":
        assert result.returncode == 4 and OUTAGE in result.stdout
    else:
        log = (root / ".team/orch/gate7.log").read_text()
        assert OUTAGE in log and log.splitlines()[-1] == "GATE60 FAILED"


def test_stale_green_is_discarded_and_new_merge_checked(repo):
    root, run = repo
    original = sh(root, "rev-parse", "HEAD")
    tip = lane(root)
    result, _ = run("mergetip.sh", "lane", tip, "feature", FAKE_MOVE_MASTER_ONCE="1")
    assert result.returncode == 0, result.stdout + result.stderr
    jobs = records()
    assert len(jobs) == 2 and all(j["state"] == "done" for j in jobs)
    winner, = [j for j in jobs if j["rev"] == sh(root, "rev-parse", "HEAD")]
    stale, = [j for j in jobs if j != winner]
    assert stale["command"][5] == original
    assert winner["command"][5] == sh(root, "rev-parse", "HEAD^1") != original
    assert sh(root, "show", "-s", "--format=%s", "HEAD^1") == "hand merge"
    assert sh(root, "rev-parse", "HEAD^2") == tip
    assert subprocess.run(["git", "merge-base", "--is-ancestor", stale["rev"], "HEAD"], cwd=root).returncode == 1
    assert stale["id"] not in (root / ".team/orch/merge.log").read_text()


def test_wait_ending_early_reattaches_to_the_same_job(repo):
    root, run = repo
    tip = lane(root)
    args = ("mergetip.sh", "lane", tip, "feature")
    times = root / ".team/orch/pytest-times.tsv"
    times.write_text("tests/test_example.py\t5\n")
    first, cmds = run(*args, FAKE_WAIT_TIMEOUT="1")
    assert first.returncode == 4 and "reattach using the same key" in first.stdout and not cmds
    queued, = records()
    assert queued["state"] == "queued" and "-C" not in queued["options"]
    assert queued["cwd"] == str(root)
    assert len(list((root / '.team/orch/mjs-inputs').glob('*.json'))) == 1
    times.write_text("tests/test_example.py\t30\n")
    second, _ = run(*args)
    assert second.returncode == 0, second.stdout + second.stderr
    finished, = records()
    assert finished["id"] == queued["id"] and finished["rev"] == sh(root, "rev-parse", "HEAD")
    assert not list((root / '.team/orch/mjs-inputs').glob('*.json'))


def test_repeated_green_gate_reattaches_after_updating_the_splat_stamp(repo):
    root, run = repo
    run("gate.sh", "17")
    first, = records()
    assert first["state"] == "done" and first["command"][-1] == "1"
    assert not list((root / '.team/orch/mjs-inputs').glob('*.json'))
    (root / '.team/orch/pytest-times.tsv').write_text('tests/test_changed.py\t99\n')
    run("gate.sh", "17")
    assert (root / ".team/orch/gate17.log").read_text().splitlines()[-1].startswith("GATE60 GREEN ")
    assert records() == [first]


def test_failed_worker_removes_terminal_input_snapshot(repo):
    root, run = repo
    (root / 'broken-pc').touch()
    sh(root, 'add', 'broken-pc')
    sh(root, 'commit', '-qm', 'synthetic failing PC build')
    run('gate.sh', '18')
    failed, = records()
    assert failed['state'] == 'failed'
    assert (root / '.team/orch/gate18.log').read_text().splitlines()[-1] == 'GATE60 FAILED'
    assert not list((root / '.team/orch/mjs-inputs').glob('*.json'))
    assert not list((root / '.team/orch/mjs-verdicts').glob('*.json'))


@pytest.mark.parametrize("loss", ["once", "twice"])
def test_only_confirmed_infrastructure_loss_retries_once(repo, loss):
    root, run = repo
    base = sh(root, "rev-parse", "HEAD")
    tip = lane(root)
    result, cmds = run("mergetip.sh", "lane", tip, "feature", FAKE_LOST=loss)
    original, retry = sorted(records(), key=lambda j: len(j["key"]))
    assert retry["key"] == original["key"] + "-retry1" and retry["rev"] == original["rev"]
    assert original["state"] == "lost"
    if loss == "once":
        assert result.returncode == 0 and retry["state"] == "done"
        assert sh(root, "rev-parse", "HEAD") == retry["rev"]
    else:
        assert result.returncode == 1 and "CHECK FAILED (MJS: synthetic host loss" in result.stdout
        assert retry["id"] in result.stdout and sh(root, "rev-parse", "HEAD") == base and not cmds


def test_splatrc1_a_rerun_count_checks_an_unchanged_failed_merge_under_a_new_key(repo):
    """m7-splatrc1: without MML_ORCH_MJS_RERUN an unchanged merge sha gets MJS's cached failed job back (old behaviour); with
    MML_ORCH_MJS_RERUN=1 (orch_automerge.py --rerun) it gets a fresh job under `...-rerun1`, and an interrupted wait reattaches to it."""
    root, run = repo
    sh(root, "checkout", "-qb", "lane")
    (root / "broken-pc").touch()
    sh(root, "add", "broken-pc")
    sh(root, "commit", "-qm", "synthetic failing PC build")
    tip = sh(root, "rev-parse", "HEAD")
    sh(root, "checkout", "-q", "master")
    args = ("mergetip.sh", "lane", tip, "feature")
    first, _ = run(*args)
    assert first.returncode == 1 and "CHECK FAILED" in first.stdout
    failed, = records()
    assert failed["state"] == "failed" and failed["key"] == "mml-merge-lane-" + failed["rev"][:12]
    again, _ = run(*args)                                         # the hold cleared by hand, no rerun: the cached job again
    assert again.returncode == 1 and records() == [failed] and failed["id"] in again.stdout
    waiting, _ = run(*args, MML_ORCH_MJS_RERUN="1", FAKE_WAIT_TIMEOUT="1")
    assert waiting.returncode == 4 and "reattach using the same key" in waiting.stdout
    queued, = [j for j in records() if j["id"] != failed["id"]]
    assert queued["key"] == failed["key"] + "-rerun1" and queued["rev"] == failed["rev"] and queued["state"] == "queued"
    second, _ = run(*args, MML_ORCH_MJS_RERUN="1")                # a later poll at the same revision: the same rerun job
    assert second.returncode == 1 and len(records()) == 2
    finished, = [j for j in records() if j["id"] != failed["id"]]
    assert finished["id"] == queued["id"] and finished["state"] == "failed" and queued["id"] in second.stdout
    bad, _ = run(*args, MML_ORCH_MJS_RERUN="x")
    assert bad.returncode == 1 and "is not a count" in bad.stdout and len(records()) == 2


def automerge_shell(root, run, tip):
    """orch_automerge.py's shell for one ready tip t9 whose merge command runs the fixture's mergetip.sh (env: .env + the argv's)."""
    import sys
    sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))
    import orch_automerge as am

    class Shell:
        env = {}

        def merge_open(self):
            return False

        def gate_running(self):
            return None

        def ready_tips(self, queue):
            return [dict(id="t9", lane="lane", rev=tip, title="feature", created=1.0)]

        def tip(self, tip_id):
            return dict(id="t9", lane="lane", rev=tip, title="feature", created=1.0, state="open", status="ready") if tip_id == "t9" else None

        def load_untitled(self):
            return {}

        def save_untitled(self, d):
            pass

        def load_held(self):
            return am.load_held(root)

        def save_held(self, d):
            am.save_held(d, root)

        def load_reruns(self):
            return am.load_reruns(root)

        def merge(self, argv):
            env = dict(self.env)
            while argv[0] == "env":
                argv = argv[1:]
                while "=" in argv[0]:
                    k, v = argv[0].split("=", 1)
                    env[k] = v
                    argv = argv[1:]
            p, _ = run(*argv, **env)
            return p.returncode, p.stdout + p.stderr

        def mark_merged(self, tip_id, sha):
            return True, ""

        def head(self):
            return sh(root, "rev-parse", "HEAD")

        def push_config(self):
            return False, "origin"

        def batch_config(self):                     # m7-batchmerge1: one ready tip, so the one-tip path either way
            return False, am.BATCH_CAP

    return am, Shell()


def test_active_polls_keep_one_job(repo):
    root, run = repo
    am, shell = automerge_shell(root, run, lane(root))
    shell.env = {"FAKE_WAIT_TIMEOUT": "1"}
    assert am.step(shell, "mml", "mergetip.sh") is None
    queued, = records()
    assert queued["state"] == "queued" and not am.load_held(root)
    assert am.step(shell, "mml", "mergetip.sh") is None and records() == [queued]
    shell.env = {}
    event, _ = am.step(shell, "mml", "mergetip.sh")                  # the waiter now sees it through
    done, = records()
    assert event.startswith("AUTOMERGE merged lane"), event
    assert done["id"] == queued["id"] and done["state"] == "done" and not done["key"].endswith(("-rerun1", "-rerun2"))
    assert am.load_held(root) == {}


def test_splatrc1fix1_a_rerun_after_the_job_failed_gets_the_fresh_key(repo):
    """The held job ended (failed): `--rerun` gives rerun 1 and the next poll checks the unchanged merge under `...-rerun1`."""
    root, run = repo
    sh(root, "checkout", "-qb", "lane")
    (root / "broken-pc").touch()
    sh(root, "add", "broken-pc")
    sh(root, "commit", "-qm", "synthetic failing PC build")
    tip = sh(root, "rev-parse", "HEAD")
    sh(root, "checkout", "-q", "master")
    am, shell = automerge_shell(root, run, tip)
    am.step(shell, "mml", "mergetip.sh")
    failed, = records()
    hold = am.load_held(root)["t9"]
    assert failed["state"] == "failed" and hold["job"] == failed["id"] and hold["key"] == failed["key"]
    assert am.request_rerun("t9", root, say=lambda x: None) == 0
    assert am.load_reruns(root)["t9"]["count"] == 1
    am.step(shell, "mml", "mergetip.sh")
    rerun, = [j for j in records() if j["id"] != failed["id"]]
    assert rerun["key"] == failed["key"] + "-rerun1" and rerun["rev"] == failed["rev"]
    assert am.load_held(root)["t9"]["key"] == rerun["key"]


@pytest.mark.parametrize("fault,reason", [
    ("header", "missing MJS host table"), ("future", "invalid MJS host row"), ("runtime", "unknown MJS runtime"),
    ("disabled", "no enabled"), ("offline", "no enabled"), ("unknown", "no enabled"),
    ("native", "no enabled"), ("empty", "no enabled"), ("bad", "invalid MJS host row"),
    ("nonzero", "non-zero exit"), ("hang", "timed out"), ("missing", "disc unreadable"),
    ("zero", "disc unreadable"), ("fifo", "disc read timed out"),
])
def test_admission_before_scratch_merge(repo, fault, reason):
    root, run = repo
    base = sh(root, "rev-parse", "HEAD")
    tip = lane(root)
    disc = Path(os.environ["FAKE_ORCH_MJS"]) / "disc"
    env = {}
    if fault in ("missing", "zero", "fifo"):
        disc.unlink()
        if fault == "zero":
            disc.touch()
        if fault == "fifo":
            os.mkfifo(disc)
    elif fault == "header":
        env["FAKE_NO_HEADER"] = "1"
    elif fault == "nonzero":
        env["FAKE_HOST_RC"] = "2"
    else:
        env["FAKE_HOSTS"] = {"runtime": "host online unknown 0/8 0/24G -",
                             "native": "win online native 0/8 0/24G 3/8", "hang": "hang",
                             "empty": "", "bad": "online docker"}.get(fault, f"host {fault} docker 0/8 0/24G -")
    res, cmds = run("mergetip.sh", "lane", tip, "feature", **env)
    assert res.returncode == 4 and reason in res.stdout, res
    assert not records() and not cmds and sh(root, "rev-parse", "HEAD") == base
    assert not (root / ".team/orch/mergetip.log").exists()
    print(f"probe {fault}: {res.stdout.strip()}")


@pytest.mark.parametrize("reply,broken", [("duplicate", False), ("empty", True)])
def test_unanswered_then_accepted(repo, reply, broken):
    root, run = repo
    tip = lane(root)
    if broken:
        sh(root, "checkout", "-q", "lane")
        (root / "broken-pc").touch()
        sh(root, "add", "broken-pc")
        sh(root, "commit", "-qm", "bad PC build")
        tip = sh(root, "rev-parse", "HEAD")
        sh(root, "checkout", "-q", "master")
    am, shell = automerge_shell(root, run, tip)
    shell.env = {"FAKE_REPLY": reply}
    assert am.step(shell, "mml", "mergetip.sh") is None and not am.load_held(root)
    queued, = records()
    assert queued["state"] == "queued"
    shell.env = {}
    event, _ = am.step(shell, "mml", "mergetip.sh")
    final, = records()
    assert final["id"] == queued["id"]
    if broken:
        assert final["state"] == "failed" and am.load_held(root)["t9"]["job"] == final["id"]
    else:
        assert final["state"] == "done" and sh(root, "rev-parse", "HEAD") == final["rev"]
    print(reply, queued["id"], final["id"], event)


@pytest.mark.parametrize("runtime", ["podman", "wsl:Ubuntu-24.04:podman", "farm"])
def test_mixed_host_table(repo, runtime):
    root, run = repo
    rows = ("old disabled docker 0/4 0/8G -\n"
            f"worker online {runtime} 8/8 24G/24G -\n\nkept in the cache of farm (farm_cache_keep): 18, 1407M")
    res, _ = run("mergetip.sh", "lane", lane(root), "feature", FAKE_HOSTS=rows)
    job, = records()
    assert res.returncode == 0 and job["state"] == "done", res
    print(runtime, "mixed host table accepted")


@pytest.mark.parametrize("reason,rc,expected", [
    ("key already used with a different submit", 3, 1),
    ("invalid image", 2, 1),
    (NO_HOST, 3, 1),
    (NO_HOST + " or invalid options", 2, 1),
    (NO_HOST, 2, 1),
    (OUTAGE, 2, 1),
    (OUTAGE, 3, 1),
    ("mjs: share /mjs is not available", 2, 1),
    ("MJS GAP: submit timed out before MJS returned a job id", 2, 4),
])
def test_admission_boundary(repo, reason, rc, expected):
    root, run = repo
    am, shell = automerge_shell(root, run, lane(root))
    shell.env = dict(FAKE_REFUSE=reason, FAKE_EXIT=str(rc), FAKE_DOWN="1" if rc == 3 else "")
    result = am.step(shell, "mml", "mergetip.sh")
    held = am.load_held(root)
    print(reason, rc, result, held)
    if expected == 1:
        assert result and reason in held["t9"]["why"]
    else:
        assert result is None and not held


@pytest.mark.parametrize("first,second", [("timeout", "named"), ("named", "other"), ("named", "timeout")])
def test_lost_red_then_next_tip(parts_repo, first, second):
    root, fake, tmp = parts_repo
    (root / "tools/demotecheck.py").write_text("""
import os, sys
if '--find-tip' in sys.argv:
    if os.environ['LOOKUP'] == 'timeout':
        sys.exit(2)
    print(os.environ['LOOKUP'])
elif os.environ.get('BAD'):
    print('demotecheck: 1 demotion(s) (1 unit file(s) read): st05:func_80112345')
    sys.exit(1)
""")
    sh(root, "add", "tools")
    sh(root, "commit", "-qm", "lookup")
    tip = parts_lane(root, "include/other.h", "#define OTHER 2\n")
    sh(root, "checkout", "-qb", "next")
    (root / "another").touch()
    sh(root, "add", "another")
    sh(root, "commit", "-qm", "next")
    other = sh(root, "rev-parse", "HEAD")
    sh(root, "checkout", "-q", "master")

    def run(script, *args, **env):
        p = subprocess.run(["bash", "tools/orch/" + script, *args], cwd=root, text=True, capture_output=True,
                           env=dict(os.environ, PATH=f"{fake}:{os.environ['PATH']}", **REAL_PYTEST, **env))
        print(p.returncode, p.stdout, p.stderr)
        return p, []

    am, shell = automerge_shell(root, run, tip)
    tips = [shell.tip("t9"), dict(shell.tip("t9"), id="t10", lane="next", rev=other, created=2.)]
    shell.ready_tips = lambda queue: tips
    shell.tip = lambda name: next(t for t in tips if t["id"] == name)
    shell.env = dict(LOOKUP=first, FAKE_REPLY="empty", BAD="1")
    assert am.step(shell, "mml", "mergetip.sh") is None
    if first == "timeout":
        assert not records() and not list((root / ".team/orch/mjs-inputs").glob("*.json"))
        shell.env["LOOKUP"] = second
        assert am.step(shell, "mml", "mergetip.sh") is None
    accepted, = records()
    assert "0:named" in accepted["command"] and "unavailable" not in accepted["command"]
    shell.env = dict(LOOKUP=second, BAD="1")
    if second == "timeout":
        assert am.step(shell, "mml", "mergetip.sh") is None and records() == [accepted]
        shell.env["LOOKUP"] = "named"
    assert am.step(shell, "mml", "mergetip.sh")
    finished, = records()
    assert finished["state"] == "failed" and am.load_held(root)["t9"]["job"] == accepted["id"]
    shell.env = dict(LOOKUP="ok")
    assert "merged next" in am.step(shell, "mml", "mergetip.sh")[0]
    assert sh(root, "rev-parse", "HEAD^2") == other


@pytest.mark.parametrize("a,b,active", [
    ("hang", "", False), ("hang", "", True), ("", "hang", False),
    ("refuse", "refuse", False), ("refuse", "", False), ("", "refuse", True),
    ("empty", "refuse", False), ("", "empty", False), ("refuse", "", True),
])
def test_parts_admission(parts_repo, a, b, active):
    root, fake, tmp = parts_repo
    parts_setup(root, fake)
    (root / "tests/test_second.py").write_text("# include/value.h\ndef test_second():\n    assert True\n")
    sh(root, "add", "tests")
    sh(root, "commit", "-qm", "second selection")
    red = not b and not active
    tip = parts_lane(root, "include/value.h", "#define VALUE 2\n" if red else "#define VALUE 1 /* edit */\n")
    p = mergetip(root, fake, tmp, tip, FAKE_PART_0=a, FAKE_PART_1=b,
                 FAKE_ACTIVE_PART="1" if active else "", **REAL_PYTEST)
    print(a, b, active, p.returncode, p.stdout)
    initial = records()
    assert len(initial) == 3 - (a == "refuse") - (b == "refuse")
    if red:
        failed, = [j for j in initial if j["state"] == "failed"]
        assert p.returncode == 1 and "CHECK FAILED" in p.stdout and failed["id"] in p.stdout
        return
    assert p.returncode == 4 and "MJS NOT NOW" in p.stdout
    if "refuse" in (a, b):
        assert OUTAGE in p.stdout
        restore_disc()
    if active:
        assert any(j.get("active") for j in initial)
    again = mergetip(root, fake, tmp, tip, **REAL_PYTEST)
    final = records()
    print("recovered", again.returncode, [(j["id"], j["state"]) for j in final])
    assert again.returncode == 0 and len(final) == 3 and all(j["state"] == "done" for j in final)
    assert {j["id"] for j in initial} <= {j["id"] for j in final}


def restore_disc():
    disc = Path(os.environ["FAKE_ORCH_MJS"]) / "disc"
    assert not disc.exists()
    disc.write_bytes(b"x")


def test_logged_outage_then_recovery(repo):
    root, run = repo
    args = ("mergetip.sh", "lane", lane(root), "feature")
    first, _ = run(*args, FAKE_REFUSE=OUTAGE, FAKE_DOWN="1")
    assert first.returncode == 4 and OUTAGE in first.stdout and not records()
    restore_disc()
    again, _ = run(*args)
    job, = records()
    assert again.returncode == 0 and job["rev"] == sh(root, "rev-parse", "HEAD")
    print(OUTAGE, "4 -> 0", job["id"])


@pytest.mark.parametrize("capacity", ["0/7 0/64G", "0/32 0/16383M", "0/? 0/48G", "0/8 0/?"])
def test_no_capable_host(repo, capacity):
    root, run = repo
    res, _ = run("mergetip.sh", "lane", lane(root), "feature", FAKE_HOSTS=f"node online docker {capacity} -")
    assert res.returncode == 4 and not records()


@pytest.mark.parametrize("stage", ["build-status", "build-logs", "products", "part-status", "part-logs"])
def test_collection_outage(parts_repo, stage):
    root, fake, tmp = parts_repo
    parts_setup(root, fake)
    tip = parts_lane(root, "include/value.h", "#define VALUE 1 /* edit */\n")
    res = mergetip(root, fake, tmp, tip, FAKE_COLLECT=stage, **REAL_PYTEST)
    initial = records()
    assert res.returncode == 4 and initial and all(j["state"] == "done" for j in initial), res
    restore_disc()
    if stage == "products":
        directory = Path(os.environ["FAKE_ORCH_MJS"])
        (directory / "saved-products").rename(directory / initial[0]["id"] / "merge-products.json")
    again = mergetip(root, fake, tmp, tip, **REAL_PYTEST)
    final = records()
    assert again.returncode == 0 and len(final) == 2, again
    assert {j["id"] for j in initial} <= {j["id"] for j in final}
    print(stage, "4 -> 0", [j["id"] for j in final])


@pytest.mark.parametrize("stage", ["build", "part"])
@pytest.mark.parametrize("fault", ["once", "twice", "active", "red", "red-logs", "red-status"])
def test_cancel_and_red_precedence(parts_repo, stage, fault):
    root, fake, tmp = parts_repo
    if stage == "part":
        parts_setup(root, fake)
    red = fault.startswith("red")
    tip = parts_lane(root, "include/value.h", "#define VALUE 2\n" if red else "#define VALUE 1 /* edit */\n")
    options = {"once": {}, "twice": {"FAKE_TWICE": "1"}, "active": {"FAKE_ACTIVE_RETRY": "1"},
               "red": {"FAKE_RED": "1"}, "red-logs": {"FAKE_COLLECT": stage + "-logs"},
               "red-status": {"FAKE_COLLECT": stage + "-status"}}[fault]
    if fault not in ("red-logs", "red-status"):
        options["FAKE_CANCEL"] = stage
    res = mergetip(root, fake, tmp, tip, **options, **REAL_PYTEST)
    jobs = [j for j in records() if j["key"].startswith("mml-mergetests-") == (stage == "part")]
    print(stage, fault, res.returncode, res.stdout, [j["key"] for j in jobs])
    assert len(jobs) == len({j["key"] for j in jobs}) == (1 if red else 2)
    if fault == "active":
        assert res.returncode == 4
        res = mergetip(root, fake, tmp, tip, **REAL_PYTEST)
        assert {j["id"] for j in jobs} <= {j["id"] for j in records()}
        assert len(records()) == 2 + (stage == "part")
    if red or fault == "twice":
        assert res.returncode == 1 and "CHECK FAILED" in res.stdout
        if fault == "red-status":
            assert "status unavailable" in res.stdout
        if fault == "twice":
            assert "cancelled again" in res.stdout
    else:
        assert res.returncode == 0, res


@pytest.mark.parametrize("fault", ["healthy", "conflict"])
def test_part_refusal_holds(parts_repo, fault):
    root, fake, tmp = parts_repo
    parts_setup(root, fake)
    tip = parts_lane(root, "include/value.h", "#define VALUE 1 /* edit */\n")
    res = mergetip(root, fake, tmp, tip, FAKE_PART_0=fault, **REAL_PYTEST)
    assert res.returncode == 1 and OUTAGE in res.stdout and len(records()) == 1


def test_probe_recovery_before_git(repo):
    root, run = repo
    tip = lane(root)
    (root / "feature").write_text("conflicting\n")
    sh(root, "add", "feature")
    sh(root, "commit", "-qm", "conflict")
    orch = root / ".team/orch"
    paused = orch / "mjs-paused"
    paused.touch()
    p, _ = run("mergetip.sh", "lane", tip, "feature")
    print(p.stdout)
    assert "MERGE CONFLICT" in p.stdout and not records()
    assert not paused.exists() and "resumed" in (orch / "am-mjs.log").read_text()
    am, _ = automerge_shell(root, run, tip)
    assert am.Shell(root).merge(["bash", "-c", "echo unavailable; exit 4"])[0] == 4
    assert paused.exists() and "paused" in (orch / "am-mjs.log").read_text()


@pytest.mark.parametrize("stage", ["build", "part"])
def test_unanswered_client(parts_repo, stage):
    root, fake, tmp = parts_repo
    parts_setup(root, fake)
    tip = parts_lane(root, "include/value.h", "#define VALUE 1 /* edit */\n")
    fault = {"BUILD_HANG": "1"} if stage == "build" else {"FAKE_PART_0": "hang"}
    first = mergetip(root, fake, tmp, tip, **fault, **REAL_PYTEST)
    initial = records()
    print(stage, first.returncode, first.stdout)
    assert first.returncode == 4 and "mjs-submit: unanswered" in first.stdout
    assert len(initial) == (1 if stage == "build" else 2)
    queued, = [j for j in initial if j["state"] == "queued"]
    again = mergetip(root, fake, tmp, tip, **REAL_PYTEST)
    final = records()
    assert again.returncode == 0 and len(final) == 2, again
    assert (queued["key"], queued["id"], "done") in [(j["key"], j["id"], j["state"]) for j in final]
    print(stage, "same key recovered", queued["id"])


@pytest.mark.parametrize("stage", ["build-status", "build-logs", "part-status", "part-logs"])
@pytest.mark.parametrize("fails", [1, 2, 12])
def test_collection_budget(parts_repo, stage, fails):
    root, fake, tmp = parts_repo
    parts_setup(root, fake)
    tip = parts_lane(root, "include/value.h", "#define VALUE 1 /* edit */\n")
    reads = Path(os.environ["FAKE_ORCH_MJS"]) / "reads"
    sleeps = tmp / "collect-sleeps.log"
    site = tmp / "site-sleep"
    site.mkdir(exist_ok=True)
    (site / "sitecustomize.py").write_text(
        f"import os, sys, time\n"
        f"if os.path.basename(sys.argv[0]) == 'mjs_job.py':\n"
        f"    _real_sleep = time.sleep\n"
        f"    def _fake_sleep(s):\n"
        f"        if sys._getframe(1).f_code.co_name == 'collect':\n"
        f"            with open({str(sleeps)!r}, 'a') as f:\n"
        f"                f.write(f'{{s}}\\n')\n"
        f"            return\n"
        f"        _real_sleep(s)\n"
        f"    time.sleep = _fake_sleep\n"
    )
    pypath = os.pathsep.join(x for x in (str(site), os.environ.get("PYTHONPATH")) if x)
    for poll, expected in enumerate([0] if fails < 3 else [4, 4, 4, 1], 1):
        result = mergetip(root, fake, tmp, tip, FLAKY_READ=stage, FAIL_READS=str(fails),
                          PYTHONPATH=pypath, **REAL_PYTEST)
        print(stage, fails, poll, result.returncode, result.stdout)
        assert result.returncode == expected, result
        assert int(reads.read_text()) == min(3 * poll, fails + 1)
        if expected:
            assert f"collection error number {3 * poll}" in result.stdout
        assert len(records()) == (1 if expected and stage.startswith("build") else 2)
    logged = [float(line) for line in sleeps.read_text().splitlines() if line.strip()]
    want_sleeps = fails if fails < 3 else 8
    assert len(logged) == want_sleeps and all(s == 3 for s in logged)


def test_collection_keys_and_partial_red(tmp_path, monkeypatch):
    import mjs_job as jobs
    monkeypatch.chdir(tmp_path)
    monkeypatch.setattr(jobs, "probe", lambda: 0)
    sleeps = []
    monkeypatch.setattr(jobs.time, "sleep", sleeps.append)
    calls = []

    def broken(*args):
        calls.append(args[1])
        raise subprocess.TimeoutExpired(args, 60)

    for key in ("first", "first", "first", "other"):
        with pytest.raises(jobs.AdmissionUnavailable):
            jobs.status(broken, "job", key, failure="^FAILED")
    assert calls == ["status", "logs"] * 12
    assert sleeps == [jobs.COLLECT_PAUSE] * 8
    with pytest.raises(ValueError, match="held after 3 deferred polls"):
        jobs.status(broken, "job", "first", failure="^FAILED")
    assert jobs.poll_file("other").read_text() == "1"
    jobs.poll_file("other").write_text("1x")
    with pytest.raises(ValueError, match="held after 1x"):
        jobs.status(broken, "job", "other", failure="^FAILED")

    def partial(*args):
        if args[1] == "status":
            return "{"
        raise subprocess.TimeoutExpired(args, 60, output=b"partial\nFAILED test\n")

    with pytest.raises(ValueError, match="FAILED test"):
        jobs.status(partial, "job", "third", failure="^FAILED.*")
    assert not jobs.poll_file("third").exists()
    print("independent poll counters, damaged counter held, partial red held immediately")


def test_active_status_clears_poll_counter_and_pauses_between_tries(tmp_path, monkeypatch):
    import mjs_job as jobs
    monkeypatch.chdir(tmp_path)
    monkeypatch.setattr(jobs, "probe", lambda: 0)
    sleeps = []
    monkeypatch.setattr(jobs.time, "sleep", sleeps.append)

    def broken(*args):
        raise subprocess.TimeoutExpired(args, 60)

    def active_reader(state):
        def _read(*args):
            return json.dumps({"id": "job", "key": "k1", "state": state, "active": True})
        return _read

    # Alternate failed polls and answered active statuses across all active states:
    # more than 3 failed polls in total, never held.
    for state in ("queued", "starting", "running", "running", "queued"):
        with pytest.raises(jobs.AdmissionUnavailable):
            jobs.status(broken, "job", "k1")
        assert jobs.poll_file("k1").read_text() == "1"
        with pytest.raises(jobs.AdmissionUnavailable, match="still active"):
            jobs.status(active_reader(state), "job", "k1")
        assert not jobs.poll_file("k1").exists()
    assert sleeps == [jobs.COLLECT_PAUSE] * 10

    # An invalid or mismatched record does not clear an existing poll count and fails closed.
    with pytest.raises(jobs.AdmissionUnavailable):
        jobs.status(broken, "job", "k2")
    assert jobs.poll_file("k2").read_text() == "1"
    with pytest.raises(ValueError, match="invalid scheduler state"):
        jobs.status(lambda *a: json.dumps({"id": "job", "key": "k2", "state": "running", "active": False}), "job", "k2")
    assert jobs.poll_file("k2").read_text() == "1"
    with pytest.raises(ValueError, match="does not match"):
        jobs.status(lambda *a: json.dumps({"id": "job", "key": "other", "state": "running", "active": True}), "job", "k2")
    assert jobs.poll_file("k2").read_text() == "1"

    # A probe outage during collect stops immediately without sleeping.
    outage_sleeps = []
    monkeypatch.setattr(jobs.time, "sleep", outage_sleeps.append)
    monkeypatch.setattr(jobs, "probe", lambda: 4)
    with pytest.raises(jobs.AdmissionUnavailable):
        jobs.collect("k3", lambda: (_ for _ in ()).throw(OSError("down")))
    assert outage_sleeps == []


@pytest.mark.parametrize("scenario", [
    "refused_submit",
    "lost_reply",
    "accepted_red",
    "collection_timeout",
    "lookup_fails_for_good",
])
def test_wingate_retro_two_polls_and_second_tip(parts_repo, scenario):
    """m7-wingate20a retro rule: replay over two polls for a round with `windows build` (make pc-win-compile):
    refused submit, lost reply, accepted red, collection timeout, and a lookup that fails for good.
    The next poll keeps the job's identity, and a second tip still goes on."""
    root, fake, tmp = parts_repo
    # Wrap fake make so pc-win-compile can be observed and faulted without breaking other targets.
    win_log = tmp / "win-compile-calls.log"
    (fake / "make").write_text(
        "#!/bin/sh -e\n"
        f"if [ \"$1\" = pc-win-compile ]; then\n"
        f"    echo \"$1\" >> {str(win_log)!r}\n"
        f"    if [ \"${{FAIL_WIN_COMPILE:-0}}\" = 1 ]; then echo 'win-compile: FAIL (planted)'; exit 1; fi\n"
        f"fi\n"
        "if [ \"$1\" = all ]; then mkdir -p build/us; touch build/us/MML.cue; fi\n"
    )
    (fake / "make").chmod(0o755)

    # First tip: touches src/pc/between.c -> triggers make pc-win-compile.
    (root / "src/pc").mkdir(parents=True, exist_ok=True)
    (root / "src/pc/between.c").write_text("int tell_v1(void) { return 0; }\n")
    sh(root, "add", "src/pc/between.c")
    sh(root, "commit", "-qm", "base pc file")

    tip1 = parts_lane(root, "src/pc/between.c", "int tell_v2(void) { return 1; }\n")

    # Second tip: docs-only -> skips make pc-win-compile.
    sh(root, "checkout", "-qb", "next")
    (root / "docs").mkdir(exist_ok=True)
    (root / "docs/note.md").write_text("docs only\n")
    sh(root, "add", "docs/note.md")
    sh(root, "commit", "-qm", "docs tip")
    tip2 = sh(root, "rev-parse", "HEAD")
    sh(root, "checkout", "-q", "master")

    if scenario == "lookup_fails_for_good":
        # Corrupt win_compile.py on tip1 only so --needed fails with exit 2 (fails closed).
        sh(root, "checkout", "-q", "lane")
        (root / "tools/pc/win/win_compile.py").write_text("import sys; sys.stderr.write('corrupt lookup\\n'); sys.exit(2)\n")
        sh(root, "add", "tools/pc/win/win_compile.py")
        sh(root, "commit", "-qm", "broken win_compile lookup")
        tip1 = sh(root, "rev-parse", "HEAD")
        sh(root, "checkout", "-q", "master")

    def run(script, *args, **env):
        p = subprocess.run(["bash", "tools/orch/" + script, *args], cwd=root, text=True, capture_output=True,
                           env=dict(os.environ, PATH=f"{fake}:{os.environ['PATH']}", **REAL_PYTEST, **env))
        return p, []

    am, shell = automerge_shell(root, run, tip1)
    tips = [shell.tip("t9"), dict(shell.tip("t9"), id="t10", lane="next", rev=tip2, created=2.)]
    merged = set()
    shell.ready_tips = lambda queue: [t for t in tips if t["id"] not in merged]
    shell.tip = lambda name: next(t for t in tips if t["id"] == name)
    shell.mark_merged = lambda tip_id, sha: (merged.add(tip_id) or True, "")

    if scenario == "refused_submit":
        shell.env = dict(FAKE_REFUSE=OUTAGE, FAKE_EXIT="3", FAKE_DOWN="1")
        res1 = am.step(shell, "mml", "mergetip.sh")
        assert res1 and OUTAGE in am.load_held(root)["t9"]["why"]
        restore_disc()
        shell.env = {}
        res2 = am.step(shell, "mml", "mergetip.sh")
        assert res2 and "merged next" in res2[0]
        assert sh(root, "rev-parse", "HEAD^2") == tip2
        assert not win_log.exists()

    elif scenario == "lost_reply":
        shell.env = dict(FAKE_REPLY="empty")
        assert am.step(shell, "mml", "mergetip.sh") is None
        first_rec, = records()
        shell.env = {}
        res2 = am.step(shell, "mml", "mergetip.sh")
        assert res2 and "merged lane" in res2[0]
        same_rec, = records()
        assert same_rec["id"] == first_rec["id"] and same_rec["key"] == first_rec["key"]
        assert win_log.read_text().splitlines() == ["pc-win-compile"]
        res3 = am.step(shell, "mml", "mergetip.sh")
        assert res3 and "merged next" in res3[0]
        assert sh(root, "rev-parse", "HEAD^2") == tip2

    elif scenario == "accepted_red":
        shell.env = dict(FAIL_WIN_COMPILE="1")
        res1 = am.step(shell, "mml", "mergetip.sh")
        assert res1 and "make pc-win-compile" in am.load_held(root)["t9"]["why"]
        held_job = am.load_held(root)["t9"]["job"]
        assert held_job == records()[0]["id"]
        assert win_log.read_text().splitlines() == ["pc-win-compile"]
        shell.env = {}
        res2 = am.step(shell, "mml", "mergetip.sh")
        assert res2 and "merged next" in res2[0]
        assert sh(root, "rev-parse", "HEAD^2") == tip2

    elif scenario == "collection_timeout":
        shell.env = dict(FLAKY_READ="build-status", FAIL_READS="3")
        assert am.step(shell, "mml", "mergetip.sh") is None
        first_rec, = records()
        shell.env = {}
        res2 = am.step(shell, "mml", "mergetip.sh")
        assert res2 and "merged lane" in res2[0]
        same_rec, = records()
        assert same_rec["id"] == first_rec["id"] and same_rec["key"] == first_rec["key"]
        assert win_log.read_text().splitlines() == ["pc-win-compile"]
        res3 = am.step(shell, "mml", "mergetip.sh")
        assert res3 and "merged next" in res3[0]
        assert sh(root, "rev-parse", "HEAD^2") == tip2

    elif scenario == "lookup_fails_for_good":
        shell.env = {}
        res1 = am.step(shell, "mml", "mergetip.sh")
        assert res1 and "windows build: cannot tell whether the merge needs it" in am.load_held(root)["t9"]["why"]
        assert not win_log.exists()
        res2 = am.step(shell, "mml", "mergetip.sh")
        assert res2 and "merged next" in res2[0]
        assert sh(root, "rev-parse", "HEAD^2") == tip2
