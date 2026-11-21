"""tools/orch/mergetests.py and its mergetip.sh step (m7-mergetests1): the pytest files a merge touches run after `make pc`; a failing one
leaves the merge staged and uncommitted with its ids on the last line. Gate 155's two shapes on the real tests, the cap, tmp repos with
fake build tools (configure.py, ninja and make are no-ops) and a real pytest on a tmp test file."""
import os
import shutil
import subprocess
import sys
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools/orch"))
import mergetests as mt  # noqa: E402


def real_tests():
    return {f"tests/{p.name}": p.read_text(errors="replace") for p in (ROOT / "tests").glob("test_*.py")}


# --- gate 155's two shapes on the real tests -------------------------------------------------------------------------------------
def test_a_libgpu_header_change_selects_the_macro_identity_test():
    """t171: include/psyq/libgpu.h gained setTagLen and tests/test_ps1_macro_identity.py failed at gate 155."""
    assert "tests/test_ps1_macro_identity.py" in mt.select(["include/psyq/libgpu.h"], real_tests())


def test_a_makefile_recipe_change_selects_test_configure_pc():
    """t183: the `make check` recipe changed and tests/test_configure_pc.py failed at gate 155."""
    assert "tests/test_configure_pc.py" in mt.select(["Makefile"], real_tests())


def test_selection_rules():
    tests = {
        "tests/test_a.py": "import mergetip_helper\n",
        "tests/test_b.py": 'sys.path.insert(0, "tools")\nfrom orch import mergetip_helper\n',
        "tests/test_c.py": 'h = ROOT / "include" / "foo.h"\n',
        "tests/test_d.py": "x = 'foo.hh' + 'xfoo.h' + 'tools/README.md'\n",
        "tests/test_team_sh.py": "foo.h\n",
        "tests/test_e.py": "nothing\n",
    }
    sel = mt.select(["tools/orch/mergetip_helper.py", "include/foo.h", "docs/README.md", "tests/test_e.py", "tests/test_gone.py"],
                    tests)
    # module by import (a, b), basename (c), not a longer name or a generic basename (d), changed itself (e), excluded or deleted not
    assert sorted(sel) == ["tests/test_a.py", "tests/test_b.py", "tests/test_c.py", "tests/test_e.py"]
    assert sel["tests/test_e.py"] == "changed" and sel["tests/test_c.py"] == "names include/foo.h"
    assert mt.select(["tools/README.md"], tests) == {"tests/test_d.py": "names tools/README.md"}


# --- the cap ---------------------------------------------------------------------------------------------------------------------
def test_the_cap():
    sel = {f"tests/test_{c}.py": "x" for c in "abcd"}
    times = {"tests/test_a.py": 300.0, "tests/test_b.py": 5.0, "tests/test_c.py": 400.0}
    assert mt.plan(sel, times, 800) == (sorted(sel), [])                      # 715 s fits
    assert mt.plan(sel, times, 600) == (["tests/test_a.py", "tests/test_b.py", "tests/test_d.py"], ["tests/test_c.py"])
    assert mt.plan(sel, None, 40) == (sorted(sel), [])                        # no times: 10 s each fits
    assert mt.plan(sel, None, 30) == ([], sorted(sel))                        # no times and over the cap: all skipped


def test_load_times(tmp_path):
    t = tmp_path / "times.tsv"
    t.write_text("3.5\ttests/test_a.py\nbad\ttests/test_b.py\n")
    assert mt.load_times(t) == {"tests/test_a.py": 3.5}
    assert mt.load_times(tmp_path / "missing.tsv") is None


# --- through mergetip.sh ---------------------------------------------------------------------------------------------------------
def git(repo, *args):
    return subprocess.run(["git", *args], cwd=repo, text=True, capture_output=True).stdout


@pytest.fixture
def repo(tmp_path):
    r = tmp_path / "repo"
    r.mkdir()
    git(r, "init", "-q", "-b", "master")
    git(r, "config", "user.name", "Mergetests test")
    git(r, "config", "user.email", "mergetests@example.invalid")
    (r / "tools/orch").mkdir(parents=True)
    for f in ("mergetip.sh", "mergetests.py"):
        shutil.copyfile(ROOT / "tools/orch" / f, r / "tools/orch" / f)
    (r / ".venv/bin").mkdir(parents=True)
    (r / ".venv/bin/python").symlink_to(sys.executable)
    (r / "configure.py").write_text("")
    (r / ".gitignore").write_text(".venv/\n.team/\n")
    (r / "include").mkdir()
    (r / "include/value.h").write_text("#define VALUE 1\n")
    (r / "include/other.h").write_text("#define OTHER 1\n")
    (r / "tests").mkdir()
    (r / "tests/test_value.py").write_text(
        "from pathlib import Path\n\n\ndef test_value():\n    assert '1' in (Path(__file__).parents[1] / 'include' / 'value.h').read_text()\n")
    git(r, "add", ".")
    git(r, "commit", "-qm", "init")
    fake = tmp_path / "fakebin"
    fake.mkdir()
    for tool in ("ninja", "make"):
        (fake / tool).write_text("#!/bin/sh\nexit 0\n")
        (fake / tool).chmod(0o755)
    return r, fake, tmp_path


def lane(r, path, text):
    git(r, "checkout", "-q", "-b", "lane")
    (r / path).write_text(text)
    git(r, "commit", "-qam", "lane")
    tip = git(r, "rev-parse", "HEAD").strip()
    git(r, "checkout", "-q", "master")
    return tip


def mergetip(r, fake, tmp, tip, **env):
    e = dict(os.environ, PATH=f"{fake}:{os.environ['PATH']}",
             MERGETESTS_PYTEST=f"{sys.executable} -m pytest --basetemp {tmp / 'bt'}", **env)
    return subprocess.run(["bash", "tools/orch/mergetip.sh", "lane", tip, "test"], cwd=r, env=e, text=True, capture_output=True,
                          stdin=subprocess.DEVNULL)


def test_a_failing_selected_test_leaves_the_merge_uncommitted(repo):
    r, fake, tmp = repo
    head = git(r, "rev-parse", "HEAD")
    res = mergetip(r, fake, tmp, lane(r, "include/value.h", "#define VALUE 2\n"))
    assert res.returncode == 1, res.stdout + res.stderr
    last = res.stdout.strip().splitlines()[-1]
    assert last.startswith("CHECK FAILED (pytest: tests/test_value.py::test_value") and "merge staged, not committed" in last
    assert git(r, "rev-parse", "HEAD") == head and (r / ".git/MERGE_HEAD").exists()
    log = (r / ".team/orch/mergetip.log").read_text()
    assert "mergetests: selected tests/test_value.py (names include/value.h)" in log and "mergetests: FAILED tests/test_value.py" in log


def test_a_passing_selected_test_commits(repo):
    r, fake, tmp = repo
    res = mergetip(r, fake, tmp, lane(r, "include/value.h", "#define VALUE 1 /* one */\n"))
    assert res.returncode == 0, res.stdout + res.stderr
    assert git(r, "log", "-1", "--format=%s").startswith("Merge lane at ")
    assert "mergetests: 1 test files passed" in (r / ".team/orch/mergetip.log").read_text()


def test_an_untouched_test_does_not_run(repo):
    r, fake, tmp = repo
    (r / "tests/test_value.py").write_text("def test_value():\n    assert False\n")   # broken, but nothing the merge changes names it
    git(r, "commit", "-qam", "broken on master")
    res = mergetip(r, fake, tmp, lane(r, "include/other.h", "#define OTHER 2\n"))
    assert res.returncode == 0, res.stdout + res.stderr
    assert "mergetests: no test to run" in (r / ".team/orch/mergetip.log").read_text()


def test_over_the_cap_without_times_skips_and_merges(repo):
    r, fake, tmp = repo
    res = mergetip(r, fake, tmp, lane(r, "include/value.h", "#define VALUE 2\n"), MERGETESTS_CAP="5")
    assert res.returncode == 0, res.stdout + res.stderr
    assert "mergetests: skipped tests/test_value.py (cap 5 s; the gate covers it)" in (r / ".team/orch/mergetip.log").read_text()
