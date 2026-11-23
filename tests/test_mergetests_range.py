"""`make mergetests-range BASE=<rev>` (m7-harden8 r1, t303): a lane runs the pytest selection tools/orch/mergetests.py makes at the merge
on its own tree before STATUS. A tmp git repo with the real Makefile and mergetests.py; synthetic files, no game data."""
import os
import shutil
import subprocess
import sys
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]


def sh(repo, *args, **kw):
    return subprocess.run(list(args), cwd=repo, text=True, capture_output=True, stdin=subprocess.DEVNULL, **kw)


@pytest.fixture
def repo(tmp_path):
    r = tmp_path / "lane"
    (r / "tools/orch/pytest_hook").mkdir(parents=True)
    (r / "tests").mkdir()
    (r / "config").mkdir()
    shutil.copyfile(ROOT / "Makefile", r / "Makefile")
    shutil.copyfile(ROOT / "tools/orch/mergetests.py", r / "tools/orch/mergetests.py")
    for f in (ROOT / "tools/orch/pytest_hook").glob("*.py"):
        shutil.copyfile(f, r / "tools/orch/pytest_hook" / f.name)
    (r / ".venv/bin").mkdir(parents=True)
    (r / ".venv/bin/python").symlink_to(sys.executable)
    (r / ".gitignore").write_text(".venv/\n.team/\n")
    (r / "config/lint_accepted.yaml").write_text("- id: a\n")
    # the t303 shape: a test that pins config/lint_accepted.yaml (named in it, not changed by the range)
    (r / "tests/test_pins.py").write_text('def test_pins():\n    assert open("config/lint_accepted.yaml").read().count("- id") == 1\n')
    (r / "tests/test_other.py").write_text("def test_other():\n    assert True\n")
    for args in (["init", "-q", "-b", "lane"], ["config", "user.name", "t"], ["config", "user.email", "t@example.invalid"],
                 ["add", "."], ["commit", "-qm", "base"]):
        sh(r, "git", *args, check=True)
    (r / "config/lint_accepted.yaml").write_text("- id: a\n- id: b\n")
    sh(r, "git", "commit", "-qam", "two accepted entries, the pinning test not updated", check=True)
    return r


def test_without_base_it_prints_the_usage():
    res = sh(ROOT, "make", "--no-print-directory", "mergetests-range")
    assert res.returncode == 2 and "usage: make mergetests-range BASE=<rev>" in res.stdout, res.stdout + res.stderr


def test_the_recipe_is_niced_and_reads_no_stdin():
    res = sh(ROOT, "make", "-n", "--no-print-directory", "mergetests-range", "BASE=HEAD", "MT_TIMES=/x/times.tsv")
    assert res.returncode == 0
    assert "nice .venv/bin/python tools/orch/mergetests.py --base HEAD --times /x/times.tsv" in res.stdout
    assert res.stdout.rstrip().endswith("< /dev/null"), res.stdout


def test_a_range_that_changes_a_pinned_config_runs_the_pinning_test(repo):
    """t303: the range changes only config/lint_accepted.yaml; the selection takes tests/test_pins.py (it names the file) and fails
    on it, as the merge did; the other test is not selected."""
    dry = sh(repo, "make", "--no-print-directory", "mergetests-range", "BASE=HEAD~1", "MT_ARGS=--dry-run")
    assert dry.returncode == 0, dry.stdout + dry.stderr
    assert "selected tests/test_pins.py (names config/lint_accepted.yaml)" in dry.stdout and "test_other" not in dry.stdout
    run = sh(repo, "make", "--no-print-directory", "mergetests-range", "BASE=HEAD~1", "MT_ARGS=--cap 120", timeout=300,
             env={**os.environ, "MERGETESTS_PYTEST": f"{sys.executable} -m pytest"})
    assert run.returncode != 0 and "tests/test_pins.py::test_pins" in run.stdout, run.stdout + run.stderr
    # control: nothing in the range, nothing to run
    none = sh(repo, "make", "--no-print-directory", "mergetests-range", "BASE=HEAD")
    assert none.returncode == 0 and "no test to run" in none.stdout, none.stdout + none.stderr
