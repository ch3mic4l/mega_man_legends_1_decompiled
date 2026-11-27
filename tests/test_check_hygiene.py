"""Synthetic Git trees: old hard-log locations fail staged and whole-tree hygiene."""
import subprocess
import sys
from pathlib import Path

import pytest

TOOL = Path(__file__).resolve().parents[1] / "tools/check_hygiene.py"


@pytest.mark.parametrize("path,rejected", [
    ("docs/hard-m7-late.md", True),
    ("docs/hard/hard-m7-late.md", False),
    ("docs/hard.md", False),
    ("docs/hard-ptrorder.md", False),
])
def test_hard_log_location(tmp_path, path, rejected):
    def git(*args):
        subprocess.run(["git", "-C", str(tmp_path), *args], check=True, capture_output=True)

    git("init", "-q")
    git("config", "user.name", "Synthetic")
    git("config", "user.email", "synthetic@example.invalid")
    doc = tmp_path / path
    doc.parent.mkdir(parents=True, exist_ok=True)
    doc.write_text("# Synthetic log\n")
    git("add", path)
    for mode in ("--staged", "--all"):
        if mode == "--all":
            git("commit", "-qm", "synthetic log")
        result = subprocess.run([sys.executable, str(TOOL), mode], cwd=tmp_path,
                                capture_output=True, text=True)
        assert result.returncode == int(rejected), result.stderr
        if rejected:
            assert f"fix: git mv {path} docs/hard/" in result.stderr
