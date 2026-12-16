"""Exercise gate bootstrap and multiprocessing choices without a mirror or game files."""
import concurrent.futures
import sys
from pathlib import Path
from unittest.mock import MagicMock, Mock

import pytest

TOOLS = Path(__file__).resolve().parents[1] / "tools"
sys.path[:0] = [str(TOOLS / "mjs"), str(TOOLS), str(TOOLS / "pc")]
import code_entry
import codesnap
import dataclash
import nullslot


@pytest.mark.parametrize("action", ["prepare", "other"])
def test_snapshot_consumer(monkeypatch, tmp_path, action):
    rev = "a" * 40
    folder = "/mjs/runs/mml-codesnap/split-" + "b" * 64
    digest = "c" * 64
    command = [".venv/bin/python", "tools/mjs/portable_code.py", action]
    # Map scheduler paths to a private checkout. Never run git or the submitted command.
    scratch = "/tmp/mjs-scratch.synthetic"
    root = tmp_path / "repo"
    (root / ".git/info").mkdir(parents=True)
    local = MagicMock(wraps=Path(scratch + "/tmp"))
    local.__truediv__.side_effect = tmp_path.__truediv__
    monkeypatch.setattr(code_entry, "Path", lambda path: Path(scratch) if path == scratch else local)
    monkeypatch.setattr(code_entry, "os", Mock(environ={"MJS_CPUS": "2", "TMPDIR": scratch + "/tmp",
                                                       "MJS_SCRATCH": scratch}, geteuid=lambda: 1000))
    monkeypatch.setattr(sys, "path", sys.path.copy())
    monkeypatch.setattr(code_entry, "run", Mock())
    monkeypatch.setattr(code_entry, "submodules", Mock())
    monkeypatch.setattr(code_entry, "tools_dir", Mock(return_value=tmp_path / "tools"))
    monkeypatch.setattr(code_entry, "subprocess", Mock(run=Mock(return_value=Mock(returncode=0))))
    monkeypatch.setattr(codesnap, "install", Mock())
    assert code_entry.main([rev, folder, digest, *command]) == 0
    code_entry.submodules.assert_called_once_with(root)
    code_entry.tools_dir.assert_called_once()
    code_entry.subprocess.run.assert_called_once_with(["nice", "-n", "19", *command], cwd=root)
    builds = [call.args[0] for call in code_entry.run.call_args_list if call.args[0][0] != "git"]
    if action == "prepare":
        codesnap.install.assert_not_called()
        assert builds == []
    else:
        codesnap.install.assert_called_once_with(folder, root, rev, digest, split=True)
        assert builds == [["bash", "tools/maspsx-patch.sh", "apply"],
                          [".venv/bin/python", "configure.py", "--code-only"]]


@pytest.mark.parametrize("scan", ["dataclash", "nullslot"])
def test_gate_pool_avoids_forkserver(monkeypatch, tmp_path, scan):
    pool = MagicMock()
    if scan == "dataclash":
        monkeypatch.setattr(dataclash, "ProcessPoolExecutor", pool)
        monkeypatch.setattr(dataclash.configure_pc, "data_elfs", lambda *args: [])
        monkeypatch.setattr(dataclash.gen_syms, "named_data", lambda root: {})
        dataclash.check(tmp_path, "main.elf")
    else:
        monkeypatch.setattr(concurrent.futures, "ProcessPoolExecutor", pool)
        monkeypatch.setattr(nullslot.pc_check, "preprocess", lambda *args: ("",))
        nullslot.scan(tmp_path, ["a.c", "b.c"], lambda *args: [], 2)
    assert pool.call_args.kwargs["mp_context"].get_start_method() == "spawn"
