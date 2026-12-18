"""tools/mjs/portable_pytest.py: stage receipts, the terminal-state prune and the caller's exits
(m7-carrysweep4; m7-carrysweep4fix1, carrysweep4 review #1/#2; m7-carrysweep4fix2, live vs unknown states).

Synthetic folders under tmp_path only; MJS, git and the archive are stubbed; no disc data.
"""
import json
import os
from pathlib import Path
import shutil
import subprocess
import sys

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path[:0] = [str(ROOT / "tools"), str(ROOT / "tools/mjs")]
import portable_pytest as pyt  # noqa: E402

JOB = "261218-150000-abc123"
OTHER = "261218-150001-def456"
OLD = 1_000_000_000.0  # years ago: age must not matter either way


def stage(scratch, name, job=JOB, receipt=None):
    """A stage folder with a source.tar and (unless job is None) a receipt; its mtime is ancient."""
    path = scratch / name
    path.mkdir(parents=True)
    (path / "source.tar").write_bytes(b"synthetic")
    if receipt is not None:
        (path / pyt.RECEIPT).write_text(receipt)
    elif job is not None:
        (path / pyt.RECEIPT).write_text(json.dumps({"job": job, "key": "k"}) + "\n")
    os.utime(path, (OLD, OLD))
    return path


def states(table):
    def status(job):
        value = table[job]
        if isinstance(value, Exception):
            raise value
        return value
    return status


# --- prune: terminal states only ------------------------------------------------------------------------------------

@pytest.mark.parametrize("state", sorted(pyt.TERMINAL))
def test_confirmed_terminal_stage_is_removed(tmp_path, state):
    old = stage(tmp_path, "pytest-a")
    assert pyt.prune_stages(tmp_path, status=states({JOB: state})) == []
    assert not old.exists()


def test_live_set_is_mjs_documented_set():
    """Oracle: a fixed table (MJS mjs/db.py: 'queued' + ACTIVE; docs/mjs.md), never derived from the tool's own set."""
    assert pyt.LIVE == {"queued", "starting", "running"} and not (pyt.LIVE & pyt.TERMINAL)


@pytest.mark.parametrize("state", ["queued", "starting", "running"])
def test_old_live_state_survives_quietly(tmp_path, state):
    old = stage(tmp_path, "pytest-a")
    assert pyt.prune_stages(tmp_path, status=states({JOB: state})) == []
    assert (old / "source.tar").exists()


@pytest.mark.parametrize("state", [
    "unknown",    # a word MJS never uses
    "paused",     # not a state docs/mjs.md or MJS documents
    "",           # empty state string
    "Done",       # a terminal name in another case: not accepted as terminal
    "running ",   # a live name with trailing space: not accepted as live
])
def test_unknown_state_survives_with_gap(tmp_path, state):
    old = stage(tmp_path, "pytest-a")
    [gap] = pyt.prune_stages(tmp_path, status=states({JOB: state}))
    assert gap.startswith("pytest-shard: GAP:") and repr(state) in gap and "neither live nor terminal" in gap
    assert "left in place" in gap and (old / "source.tar").exists()


def test_failed_status_query_survives_with_gap(tmp_path):
    old = stage(tmp_path, "pytest-a")
    [gap] = pyt.prune_stages(tmp_path, status=states({JOB: pyt.StatusError("mjs status x exited 1")}))
    assert gap.startswith("pytest-shard: GAP:") and "left in place" in gap and old.exists()


def test_receipt_selects_the_job_queried(tmp_path):
    """Identity: the receipt's job id alone decides; another job's terminal state never removes this stage."""
    a = stage(tmp_path, "pytest-a", job=JOB)
    b = stage(tmp_path, "pytest-b", job=OTHER)
    asked = []

    def status(job):
        asked.append(job)
        return {JOB: "running", OTHER: "done"}[job]
    assert pyt.prune_stages(tmp_path, status=status) == []
    assert asked == [JOB, OTHER] and a.exists() and not b.exists()


def test_old_stage_without_receipt_survives_with_gap(tmp_path):
    old = stage(tmp_path, "pytest-a", job=None)
    [gap] = pyt.prune_stages(tmp_path, status=lambda job: pytest.fail("queried without a receipt"))
    assert "no job receipt" in gap and old.exists()


@pytest.mark.parametrize("text, why", [
    ("{not json", "unreadable job receipt"),          # not RFC 8259 JSON
    ("[\"261218-150000-abc123\"]", "names no MJS job id"),  # JSON, not an object
    ("{}", "names no MJS job id"),                    # object without "job"
    ('{"job": 5}', "names no MJS job id"),            # "job" not a string
    ('{"job": "261218-15000-abc123"}', "names no MJS job id"),  # string, not an MJS id
    ('{"job": "../261218-150000-abc123"}', "names no MJS job id"),
])
def test_bad_receipt_survives_with_gap(tmp_path, text, why):
    old = stage(tmp_path, "pytest-a", receipt=text)
    [gap] = pyt.prune_stages(tmp_path, status=lambda job: pytest.fail("queried a bad receipt"))
    assert why in gap and old.exists()


def test_linked_receipt_survives_with_gap(tmp_path):
    old = stage(tmp_path, "pytest-a", job=None)
    real = tmp_path / "real.json"
    real.write_text(json.dumps({"job": JOB}))
    (old / pyt.RECEIPT).symlink_to(real)
    [gap] = pyt.prune_stages(tmp_path, status=states({JOB: "done"}))
    assert "is a link" in gap and old.exists()


def test_only_pytest_folders_are_candidates(tmp_path):
    other = stage(tmp_path, "keep-me")
    assert pyt.prune_stages(tmp_path, status=states({JOB: "done"})) == []
    assert other.exists()


def test_missing_scratch_is_nothing_to_prune(tmp_path):
    assert pyt.prune_stages(tmp_path / "absent", status=states({})) == []


def test_unlistable_scratch_is_a_gap(tmp_path):
    scratch = tmp_path / "file"
    scratch.write_text("not a folder")
    [gap] = pyt.prune_stages(scratch, status=states({}))
    assert gap.startswith("pytest-shard: GAP: cannot list") and "nothing pruned" in gap


def test_link_is_a_gap_and_its_target_survives(tmp_path):
    scratch = tmp_path / "scratch"
    scratch.mkdir()
    target = stage(tmp_path, "elsewhere")
    link = scratch / "pytest-link"
    link.symlink_to(target)
    [gap] = pyt.prune_stages(scratch, status=states({JOB: "done"}))
    assert "is not a plain folder" in gap
    assert link.is_symlink() and (target / "source.tar").exists()


def test_plain_file_is_a_gap(tmp_path):
    f = tmp_path / "pytest-file"
    f.write_text("x")
    [gap] = pyt.prune_stages(tmp_path, status=states({}))
    assert "is not a plain folder" in gap and f.exists()


def test_failed_removal_is_a_gap(tmp_path, monkeypatch):
    old = stage(tmp_path, "pytest-old")

    def refuse(path):
        raise PermissionError(13, "Permission denied", str(path))
    monkeypatch.setattr(pyt.shutil, "rmtree", refuse)
    [gap] = pyt.prune_stages(tmp_path, status=states({JOB: "done"}))
    assert gap.startswith("pytest-shard: GAP: cannot prune") and "Permission denied" in gap
    assert old.exists()


def test_stage_vanished_under_another_pruner_is_not_a_gap(tmp_path, monkeypatch):
    stage(tmp_path, "pytest-old")

    def gone(path):
        real_rmtree(path)
        raise FileNotFoundError(2, "No such file or directory", str(path))
    real_rmtree = shutil.rmtree
    monkeypatch.setattr(pyt.shutil, "rmtree", gone)
    assert pyt.prune_stages(tmp_path, status=states({JOB: "done"})) == []


# --- mjs_status: the `mjs status --json` child and its reply ---------------------------------------------------------

def fake_status_run(monkeypatch, *, rc=0, stdout="", exc=None):
    seen = []

    def run(argv, **kw):
        seen.append(list(argv))
        if exc is not None:
            raise exc
        return subprocess.CompletedProcess(argv, rc, stdout, "")
    monkeypatch.setattr(pyt.subprocess, "run", run)
    return seen


def test_status_reads_the_state(monkeypatch):
    seen = fake_status_run(monkeypatch, stdout=json.dumps({"id": JOB, "state": "done"}))
    assert pyt.mjs_status(JOB) == "done"
    assert seen == [["mjs", "status", JOB, "--json"]]


@pytest.mark.parametrize("kw, why", [
    (dict(rc=1, stdout=json.dumps({"id": JOB, "state": "done"})), "exited 1"),  # non-zero exit, even with a terminal reply
    (dict(exc=subprocess.TimeoutExpired(["mjs"], 10)), "did not run"),
    (dict(exc=FileNotFoundError(2, "No such file", "mjs")), "did not run"),
    (dict(stdout="done"), "printed no JSON"),                                     # not JSON
    (dict(stdout=""), "printed no JSON"),
    (dict(stdout=json.dumps(["done"])), "no state"),                              # JSON, not an object
    (dict(stdout=json.dumps({"id": OTHER, "state": "done"})), "no state"),        # another job's reply
    (dict(stdout=json.dumps({"id": JOB})), "no state"),                           # no state
    (dict(stdout=json.dumps({"id": JOB, "state": None})), "no state"),            # state not a string
])
def test_status_fails_closed(monkeypatch, kw, why):
    fake_status_run(monkeypatch, **kw)
    with pytest.raises(pyt.StatusError, match=why):
        pyt.mjs_status(JOB)


def test_prune_with_real_status_keeps_stage_when_mjs_status_fails(monkeypatch, tmp_path):
    old = stage(tmp_path, "pytest-a")
    fake_status_run(monkeypatch, rc=2, stdout=json.dumps({"id": JOB, "state": "done"}))
    [gap] = pyt.prune_stages(tmp_path)
    assert "exited 2" in gap and old.exists()


# --- main: submission, receipt, exits, identity --------------------------------------------------------------------

def caller(monkeypatch, tmp_path, *, sha="a" * 40, show=None, archive_rc=0, reply=None, status=None):
    """Stub every child of main(); return (scratch, record). REPLY = (rc, stdout, stderr) of `mjs run`, or an exception."""
    home = tmp_path / "home"
    scratch = home / pyt.SCRATCH
    record = dict(show=[], archive=[], submit=[])
    monkeypatch.setattr(sys, "argv", ["portable_pytest.py", "HEAD"])
    monkeypatch.delenv("MJS_NODE", raising=False)
    monkeypatch.delenv("MJS_JOB_ID", raising=False)
    monkeypatch.setattr(pyt, "Path", type("P", (type(Path()),), {"home": staticmethod(lambda: home)}))
    monkeypatch.setattr(pyt.mjs_run, "git", lambda *a: sha)
    monkeypatch.setattr(pyt.mjs_run, "image_tag", lambda: "img")

    def check_output(argv, **kw):
        record["show"].append(list(argv))
        if show is not None:
            return show(argv)
        return (ROOT / argv[-1].split(":", 1)[1]).read_bytes()
    monkeypatch.setattr(pyt.subprocess, "check_output", check_output)

    def run(argv, **kw):
        if argv[:2] == ["git", "archive"]:
            record["archive"].append(list(argv))
            if archive_rc:
                raise subprocess.CalledProcessError(archive_rc, argv)
            Path(argv[argv.index("-o") + 1]).write_bytes(b"tar")
            return subprocess.CompletedProcess(argv, 0)
        if argv[:2] == ["mjs", "run"]:
            record["submit"].append(list(argv))
            if isinstance(reply, BaseException):
                raise reply
            rc, out, err = reply if reply is not None else (0, JOB + "\n", "")
            return subprocess.CompletedProcess(argv, rc, out, err)
        if argv[:2] == ["mjs", "status"]:
            return subprocess.CompletedProcess(argv, 0, json.dumps({"id": argv[2], "state": (status or {})[argv[2]]}), "")
        pytest.fail("unexpected child " + repr(argv))
    monkeypatch.setattr(pyt.subprocess, "run", run)
    monkeypatch.setattr(pyt.subprocess, "call", lambda *a, **kw: pytest.fail("subprocess.call is not used"))
    return scratch, record


def key_of(argv):
    return argv[argv.index("--key") + 1]


def test_main_writes_a_receipt_and_prunes_only_terminal(monkeypatch, tmp_path, capsys):
    scratch, record = caller(monkeypatch, tmp_path, status={OTHER: "done", "261218-150002-aaaaaa": "queued"})
    done = stage(scratch, "pytest-done", job=OTHER)
    queued = stage(scratch, "pytest-queued", job="261218-150002-aaaaaa")
    (scratch / "pytest-file").write_text("x")
    assert pyt.main() == 0
    [argv] = record["submit"]
    bundle = Path(argv[argv.index("--input") + 1])
    assert bundle.parent.parent == scratch and bundle.parent.name.startswith("pytest-")
    assert json.loads((bundle.parent / pyt.RECEIPT).read_text()) == {"job": JOB, "key": "mml-source-pytest-" + "a" * 40}
    assert not done.exists() and queued.exists()
    out = capsys.readouterr()
    assert "pytest-shard: GAP:" in out.err and "receipt=" in out.out


def test_main_accepts_the_mjs_job_line_on_stderr(monkeypatch, tmp_path):
    scratch, record = caller(monkeypatch, tmp_path, reply=(0, "", "mjs: job " + JOB + "\n"))
    assert pyt.main() == 0
    [stage_dir] = scratch.glob("pytest-*")
    assert json.loads((stage_dir / pyt.RECEIPT).read_text())["job"] == JOB


def test_changed_resolved_sha_alone_changes_the_reuse_key(monkeypatch, tmp_path):
    """Identity: the key is built from the resolved full sha; the name given (HEAD) is the same in both runs."""
    keys = []
    for sha in ("a" * 40, "b" * 40):
        _, record = caller(monkeypatch, tmp_path / sha[0], sha=sha)
        assert pyt.main() == 0
        [argv] = record["submit"]
        keys.append(key_of(argv))
    assert keys == ["mml-source-pytest-" + "a" * 40, "mml-source-pytest-" + "b" * 40]


def test_main_stops_on_a_failed_rev_parse(monkeypatch, tmp_path):
    """Exit status: a revision git cannot resolve stops main before any show, stage, archive or submit."""
    scratch, record = caller(monkeypatch, tmp_path)
    def rev_parse(*a):
        raise subprocess.CalledProcessError(128, ["git", *a])
    monkeypatch.setattr(pyt.mjs_run, "git", rev_parse)
    with pytest.raises(subprocess.CalledProcessError):
        pyt.main()
    assert record == dict(show=[], archive=[], submit=[]) and not scratch.exists()


def test_main_stops_on_a_failed_git_show(monkeypatch, tmp_path):
    def show(argv):
        raise subprocess.CalledProcessError(128, argv)
    scratch, record = caller(monkeypatch, tmp_path, show=show)
    with pytest.raises(subprocess.CalledProcessError):
        pyt.main()
    assert record["archive"] == [] and record["submit"] == [] and not scratch.exists()


def test_main_refuses_a_changed_image_recipe(monkeypatch, tmp_path):
    scratch, record = caller(monkeypatch, tmp_path, show=lambda argv: b"another recipe\n")
    with pytest.raises(SystemExit) as e:
        pyt.main()
    assert e.value.code == 2 and record["archive"] == [] and record["submit"] == []


def test_main_stops_on_a_failed_archive_and_removes_its_stage(monkeypatch, tmp_path):
    scratch, record = caller(monkeypatch, tmp_path, archive_rc=128)
    with pytest.raises(subprocess.CalledProcessError):
        pyt.main()
    assert record["submit"] == [] and list(scratch.glob("pytest-*")) == []


@pytest.mark.parametrize("rc", [1, 3, 75])
def test_nonzero_mjs_run_reaches_the_exit_and_keeps_the_stage(monkeypatch, tmp_path, capsys, rc):
    scratch, _ = caller(monkeypatch, tmp_path, reply=(rc, "", "mjs: refused\n"))
    assert pyt.main() == rc
    [stage_dir] = scratch.glob("pytest-*")
    assert (stage_dir / "source.tar").exists() and not (stage_dir / pyt.RECEIPT).exists()
    assert f"GAP: mjs run exited {rc}" in capsys.readouterr().err


def test_nonzero_mjs_run_with_a_job_id_still_fails(monkeypatch, tmp_path):
    scratch, _ = caller(monkeypatch, tmp_path, reply=(1, JOB + "\n", ""))
    assert pyt.main() == 1
    [stage_dir] = scratch.glob("pytest-*")
    assert not (stage_dir / pyt.RECEIPT).exists()


@pytest.mark.parametrize("out", ["", "accepted\n", JOB + "\n" + OTHER + "\n"])
def test_zero_mjs_run_without_one_job_id_is_a_gap(monkeypatch, tmp_path, capsys, out):
    scratch, _ = caller(monkeypatch, tmp_path, reply=(0, out, ""))
    assert pyt.main() == 2
    [stage_dir] = scratch.glob("pytest-*")
    assert not (stage_dir / pyt.RECEIPT).exists()
    assert "no single job id" in capsys.readouterr().err


def test_timed_out_mjs_run_is_a_gap(monkeypatch, tmp_path, capsys):
    scratch, _ = caller(monkeypatch, tmp_path, reply=subprocess.TimeoutExpired(["mjs"], 300))
    assert pyt.main() == 124
    [stage_dir] = scratch.glob("pytest-*")
    assert (stage_dir / "source.tar").exists() and not (stage_dir / pyt.RECEIPT).exists()
    assert "mjs run timed out" in capsys.readouterr().err


def test_main_refuses_inside_a_job(monkeypatch, tmp_path):
    _, record = caller(monkeypatch, tmp_path)
    monkeypatch.setenv("MJS_JOB_ID", JOB)
    with pytest.raises(SystemExit):
        pyt.main()
    assert record["submit"] == []
