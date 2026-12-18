"""tools/mjs/portable_pytest.py staging folder and its age prune (m7-carrysweep4; farmmore1fix1 review #1).

Synthetic folders under tmp_path only; no MJS, no git archive, no disc data.
"""
import os
from pathlib import Path
import shutil
import subprocess
import sys
import time

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path[:0] = [str(ROOT / "tools"), str(ROOT / "tools/mjs")]
import portable_pytest as pyt  # noqa: E402

NOW = 1_800_000_000.0
DAY = 86400


def stage(scratch, name, age_days):
    path = scratch / name
    path.mkdir(parents=True)
    (path / "source.tar").write_bytes(b"synthetic")
    os.utime(path, (NOW - age_days * DAY, NOW - age_days * DAY))
    return path


def test_old_stage_removed_fresh_kept(tmp_path):
    old = stage(tmp_path, "pytest-old", pyt.STAGE_DAYS + 1)
    fresh = stage(tmp_path, "pytest-fresh", pyt.STAGE_DAYS - 1)
    assert pyt.prune_stages(tmp_path, now=NOW) == []
    assert not old.exists() and fresh.exists()


def test_only_pytest_folders_are_candidates(tmp_path):
    other = stage(tmp_path, "keep-me", 100)
    assert pyt.prune_stages(tmp_path, now=NOW) == []
    assert other.exists()


def test_missing_scratch_is_nothing_to_prune(tmp_path):
    assert pyt.prune_stages(tmp_path / "absent", now=NOW) == []


def test_unlistable_scratch_is_a_gap(tmp_path):
    scratch = tmp_path / "file"
    scratch.write_text("not a folder")
    [gap] = pyt.prune_stages(scratch, now=NOW)
    assert gap.startswith("pytest-shard: GAP: cannot list") and "nothing pruned" in gap


def test_link_is_a_gap_and_its_target_survives(tmp_path):
    scratch = tmp_path / "scratch"
    scratch.mkdir()
    target = stage(tmp_path, "elsewhere", 100)
    link = scratch / "pytest-link"
    link.symlink_to(target)
    os.utime(link, (NOW - 100 * DAY,) * 2, follow_symlinks=False)
    [gap] = pyt.prune_stages(scratch, now=NOW)
    assert "is not a plain folder" in gap
    assert link.is_symlink() and (target / "source.tar").exists()


def test_plain_file_is_a_gap(tmp_path):
    f = tmp_path / "pytest-file"
    f.write_text("x")
    os.utime(f, (NOW - 100 * DAY,) * 2)
    [gap] = pyt.prune_stages(tmp_path, now=NOW)
    assert "is not a plain folder" in gap and f.exists()


def test_failed_removal_is_a_gap(tmp_path, monkeypatch):
    old = stage(tmp_path, "pytest-old", 100)

    def refuse(path):
        raise PermissionError(13, "Permission denied", str(path))
    monkeypatch.setattr(pyt.shutil, "rmtree", refuse)
    [gap] = pyt.prune_stages(tmp_path, now=NOW)
    assert gap.startswith("pytest-shard: GAP: cannot prune") and "Permission denied" in gap
    assert old.exists()


def test_stage_vanished_under_another_pruner_is_not_a_gap(tmp_path, monkeypatch):
    stage(tmp_path, "pytest-old", 100)

    def gone(path):
        real_rmtree(path)
        raise FileNotFoundError(2, "No such file or directory", str(path))
    real_rmtree = shutil.rmtree
    monkeypatch.setattr(pyt.shutil, "rmtree", gone)
    assert pyt.prune_stages(tmp_path, now=NOW) == []


def test_main_stages_in_the_tool_folder_and_prints_prune_gaps(monkeypatch, tmp_path, capsys):
    home = tmp_path / "home"
    scratch = home / pyt.SCRATCH
    old = scratch / "pytest-old"
    old.mkdir(parents=True)
    week_ago = time.time() - (pyt.STAGE_DAYS + 1) * DAY
    os.utime(old, (week_ago, week_ago))
    (scratch / "pytest-file").write_text("x")
    monkeypatch.setattr(sys, "argv", ["portable_pytest.py", "HEAD"])
    monkeypatch.delenv("MJS_NODE", raising=False)
    monkeypatch.delenv("MJS_JOB_ID", raising=False)
    monkeypatch.setattr(pyt, "Path", type("P", (type(Path()),), {"home": staticmethod(lambda: home)}))
    monkeypatch.setattr(pyt.mjs_run, "git", lambda *a: "a" * 40)
    monkeypatch.setattr(pyt.mjs_run, "image_tag", lambda: "img")
    monkeypatch.setattr(pyt.subprocess, "check_output", lambda argv, **kw: (ROOT / argv[-1].split(":", 1)[1]).read_bytes())
    archived = []
    monkeypatch.setattr(pyt.subprocess, "run", lambda args, **kw: archived.append(list(args)) or
                        subprocess.CompletedProcess(args, 0))
    seen = []
    monkeypatch.setattr(pyt.subprocess, "call", lambda args, **kw: seen.append(list(args)) or 0)
    assert pyt.main() == 0
    [args] = seen
    bundle = Path(args[args.index("--input") + 1])
    assert bundle.parent.parent == scratch and bundle.parent.name.startswith("pytest-")
    assert "farmmore1fix1" not in str(bundle)
    assert not old.exists()
    assert "pytest-shard: GAP:" in capsys.readouterr().err


def test_main_stops_on_a_failed_archive(monkeypatch, tmp_path):
    monkeypatch.setattr(sys, "argv", ["portable_pytest.py", "HEAD"])
    monkeypatch.delenv("MJS_NODE", raising=False)
    monkeypatch.delenv("MJS_JOB_ID", raising=False)
    monkeypatch.setattr(pyt, "Path", type("P", (type(Path()),), {"home": staticmethod(lambda: tmp_path)}))
    monkeypatch.setattr(pyt.mjs_run, "git", lambda *a: "a" * 40)
    monkeypatch.setattr(pyt.subprocess, "check_output", lambda argv, **kw: (ROOT / argv[-1].split(":", 1)[1]).read_bytes())

    def fail(args, **kw):
        raise subprocess.CalledProcessError(128, args)
    monkeypatch.setattr(pyt.subprocess, "run", fail)
    monkeypatch.setattr(pyt.subprocess, "call", lambda *a, **kw: pytest.fail("submitted after a failed git archive"))
    with pytest.raises(subprocess.CalledProcessError):
        pyt.main()
