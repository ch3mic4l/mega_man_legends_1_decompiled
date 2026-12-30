"""tools/orch/mergetests.py and its mergetip.sh step (m7-mergetests1, m7-mergetests1fix): the pytest files a merge touches run after
`make pc`; a failing one aborts the merge (nothing committed, the tree back to master's HEAD) with its ids on the last line. Gate 155's two
shapes on the real tests, the cap and its order, tmp repos with fake build tools (only make all creates a BASE product), a fake pytest
for the failure and a real pytest on a tmp test file for the rest."""
import contextlib
import json
import os
import re
import select
import shutil
import signal
import subprocess
import sys
from pathlib import Path

import pytest

import ready_clock
from orch_mjs import install, install_value_build_tools

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools/orch"))
import mergetests as mt  # noqa: E402


@pytest.fixture(autouse=True)
def serial_by_default(monkeypatch):
    """The tests below written before m7-parpytest1 test the serial path (MERGETESTS_WORKERS=0, as before); the -n ones set it."""
    monkeypatch.setenv("MERGETESTS_WORKERS", "0")
    monkeypatch.delenv("MERGETESTS_MEMMAX", raising=False)
    # m7-mergecap1: on a farm node tmp_path is NFS, and the local-temp move would change the env these tests assert on (and that of
    # the mergetip runs they start); the tests of the move (net_root) turn it back on
    monkeypatch.setenv("MERGETESTS_LOCAL_TMP", "0")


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
    # a gate-excluded suite is never picked for naming a path, but always when it changed itself (m7-mergetests1fix)
    assert mt.select(["tests/test_team_sh.py"], tests) == {"tests/test_team_sh.py": "changed"}


def test_a_lint_baseline_change_selects_test_lint_baseline():
    """t1146 (m7-baselinered1): the st00 baseline file changed; tests/test_lint_baseline.py names only the folder and the st05 file."""
    path = "config/lint_baseline/devicelint.ovl.st00.yaml"
    assert mt.select([path], real_tests()).get("tests/test_lint_baseline.py") == f"names config/lint_baseline/ (holds {path})"


def test_directory_selection_rules():
    tests = {
        "tests/test_f.py": 'base = ROOT / "config/lint_baseline"\n',            # an existing folder, no trailing slash
        "tests/test_g.py": "prefix = 'src/ovl/st05/'\n",                       # a trailing slash
        "tests/test_h.py": 'p = "config/lint_baseline/one.yaml"\n',            # a file in it: not the folder
        "tests/test_i.py": 'scan = "config/"\n',                               # a bare top folder: rule (c) only
        "tests/test_j.py": 'sys.path.insert(0, str(ROOT / "config/lint_baseline"))\n',   # import folder
        "tests/test_k.py": 'p = "config/lint_baselines/x"\n',                  # a longer name
        "tests/test_team_sh.py": '"config/lint_baseline"\n',                   # gate-excluded
    }
    assert mt.select(["config/lint_baseline/two.yaml"], tests) == {
        "tests/test_f.py": "names config/lint_baseline/ (holds config/lint_baseline/two.yaml)"}
    assert mt.select(["src/ovl/st05/title_intro_raid_scenes.c"], tests) == {"tests/test_g.py": "names src/ovl/st05/ (holds src/ovl/st05/title_intro_raid_scenes.c)"}
    # a file the test names keeps rule (b)'s reason
    assert mt.select(["config/lint_baseline/one.yaml"], tests)["tests/test_h.py"] == "names config/lint_baseline/one.yaml"
    assert mt.dir_tokens('x = f"{d}/a/b" + "c/d/" + "e"\n') == {"c/d"}


def test_a_changed_pc_shutdown_test_is_selected():
    """review m7-mergetests1 #3: tests/test_pc_shutdown.py, changed, is in the selection (run with the gate's -k 'not san')."""
    assert mt.select(["tests/test_pc_shutdown.py"], real_tests()).get("tests/test_pc_shutdown.py") == "changed"
    assert mt.FILTERS["tests/test_pc_shutdown.py"] == "not san"


# --- tree scanners (m7-mergesel1): tests that walk the committed tree name none of the files they cover ---------------------------
def test_a_tools_change_selects_the_tools_scanner():
    """t788 added "master" literals under tools/mjs/; tests/test_branches.py walks `git ls-files tools`, named none, and was not run."""
    sel = mt.select(["tools/mjs/run.py", "tools/mjs/submit.py"], real_tests())
    assert sel["tests/test_branches.py"] == "scans tools/"


def test_a_change_outside_every_scope_selects_no_scanner():
    paths = ["docs/hard.md", "docs/zz_none.h"]
    assert not any(p.startswith(q) for p in paths for qs in mt.SCANS.values() for q in qs)
    # no scope picks a scanner (the guard file may still name such a path itself: rule b, reason "names ...")
    assert not [r for r in mt.select(paths, real_tests()).values() if r.startswith("scans ")]


def test_scanner_reasons_order_and_exclusion(monkeypatch):
    tests = {"tests/test_s.py": "walks the tree\n", "tests/test_n.py": 'p = "tools/x.py"\n', "tests/test_team_sh.py": "walks\n"}
    monkeypatch.setattr(mt, "SCANS", {"tests/test_s.py": ("tools/",), "tests/test_n.py": ("tools/",),
                                      "tests/test_team_sh.py": ("tools/",), "tests/test_gone.py": ("tools/",)})
    # a scanner is picked by its prefix; a file that names the path keeps that reason; EXCLUDED wins; a scanner not in the tree is not
    assert mt.select(["tools/x.py"], tests) == {"tests/test_n.py": "names tools/x.py", "tests/test_s.py": "scans tools/"}
    assert mt.select(["tests/test_s.py", "tools/y.sh"], tests)["tests/test_s.py"] == "changed"
    assert mt.select(["src/x.c"], tests) == {}
    # rule (c) still ranks after the changed files in the plan
    assert mt.plan(mt.select(["tools/x.py", "tests/test_team_sh.py"], tests), None, 1e9)[0][0] == "tests/test_team_sh.py"


# The guard: a test file that walks the real tree (a `git ls-files` statement run on ROOT, or a glob of a ROOT folder) must be in
# mt.SCANS or here, with the reason it is no scanner of committed files whose names it leaves out.
NOT_SCANNERS = {
    "tests/test_decompile.py": "globs asm/ (generated by splat, gitignored), not the committed tree",
    "tests/test_ld_rebase.py": "globs build/us linker scripts, build output",
    "tests/test_mjs_gate.py": "draws random tracked paths as sample input for a comparison of two selections, asserts nothing about them",
    "tests/test_shift.py": "globs build/us/ovl, build output",
    "tests/test_vk_inputs.py": "its glob of a ROOT folder is a line of a sample module it writes to tmp_path, never run on the tree",
    "tests/test_xa_check.py": "checks that nothing was written at the repo root, scans no tracked file",
}
GLOB = re.compile(r"\(\s*ROOT\s*/[^()\n]*\)\.r?glob\(|\bROOT\.r?glob\(")
LS_FILES = re.compile(r'"ls-files"')


def walks_real_tree(text):
    if GLOB.search(text):
        return True
    for m in LS_FILES.finditer(text):
        start, depth, i = text.rfind("\n", 0, m.start()) + 1, 0, None
        for _ in range(4):                                           # back to the statement's first line: lines ending open
            prev = text.rfind("\n", 0, max(start - 1, 0)) + 1
            if start == 0 or not text[prev:start - 1].rstrip().endswith(("(", "[", "{", ",")):
                break
            start = prev
        for i, ch in enumerate(text[start:start + 600], start):      # the whole statement: to the newline where the brackets close
            depth += ch in "([{"
            depth -= ch in ")]}"
            if ch == "\n" and depth <= 0 and i > m.start():
                break
        end = i if i is not None else start
        if re.search(r"\bROOT\b", text[start:end]):
            return True
    return False


def unregistered_walkers(tests):
    return {t for t, text in tests.items() if walks_real_tree(text)} - set(mt.SCANS) - set(NOT_SCANNERS)


def test_every_real_tree_walker_is_a_known_scanner_or_listed():
    assert unregistered_walkers(real_tests()) == set(), "add each to mt.SCANS (its prefixes) or NOT_SCANNERS (why not)"
    assert set(mt.SCANS) | set(NOT_SCANNERS) <= set(real_tests()), "a listed test file is gone"
    assert not set(mt.SCANS) & set(NOT_SCANNERS)


def test_the_guard_pattern_controls():
    assert walks_real_tree('files = subprocess.check_output(["git", "ls-files", "tools"], cwd=ROOT, text=True)\n')
    assert walks_real_tree('files = subprocess.check_output(\n    ["git", "ls-files", "-z", "--", "tools/"],\n    cwd=ROOT,\n)\n')
    assert walks_real_tree('t = subprocess.run(["git", "-C", str(ROOT), "ls-files", "-z"], capture_output=True)\n')
    assert walks_real_tree('live = {p.stem for p in (ROOT / "src").rglob("*.c")}\n')
    assert not walks_real_tree('assert git(conflict(r), "ls-files", "-u", path)\nx = ROOT\n')
    assert not walks_real_tree('tracked = subprocess.run(["git", "ls-files", "-z"], cwd=tree)\n')
    assert not walks_real_tree('for p in tmp_path.rglob("*"):\n    pass\n')
    real = real_tests()        # the three real `git ls-files` walkers of 2026-12-05, one of them over three lines
    assert all(walks_real_tree(real[t]) for t in ("tests/test_branches.py", "tests/test_farm_placement.py", "tests/test_rename.py"))


def test_a_new_test_file_selects_the_guard_and_the_guard_rejects_an_unregistered_walker():
    """review m7-mergesel1 r1 #1: the guard reads every tests/test_*.py, so any changed test file selects it (SCANS, tests/), and
    a new ROOT walker in neither SCANS nor NOT_SCANNERS fails it."""
    name = "tests/test_" + "_".join(("new", "tree", "scan")) + ".py"    # built, so this file does not name it (rule b)
    new = 'files = subprocess.check_output(["git", "ls-files", "src"], cwd=ROOT, text=True)\n'
    tests = {**real_tests(), name: new}
    sel = mt.select([name], tests)
    assert sel["tests/test_orch_mergetests.py"] == "scans tests/"
    assert sel[name] == "changed"
    assert unregistered_walkers(tests) == {name}
    assert unregistered_walkers({name: 'live = {p.stem for p in (ROOT / "tools").rglob("*.py")}\n'}) == {name}


# --- the cap ---------------------------------------------------------------------------------------------------------------------
def test_the_cap():
    sel = {f"tests/test_{c}.py": "x" for c in "abcd"}
    times = {"tests/test_a.py": 300.0, "tests/test_b.py": 5.0, "tests/test_c.py": 400.0}
    # stored-time order (not filename order) whether it fits or not
    assert mt.plan(sel, times, 800) == (["tests/test_b.py", "tests/test_d.py", "tests/test_a.py", "tests/test_c.py"], [])   # 715 s fits
    assert mt.plan(sel, times, 600) == mt.plan(sel, times, 800)
    assert mt.plan(sel, None, 40) == (sorted(sel), [])                        # no times: 10 s each fits, by name
    assert mt.plan(sel, None, 30) == (sorted(sel), [])


def test_changed_files_first_inside_the_cap():
    """review m7-mergetests1 #3: a changed test file is taken first, before cheaper files that only name a path."""
    sel = {"tests/test_a.py": "names x", "tests/test_b.py": "names x", "tests/test_z.py": "changed"}
    times = {"tests/test_a.py": 5.0, "tests/test_b.py": 20.0, "tests/test_z.py": 50.0}
    assert mt.plan(sel, times, 100) == (["tests/test_z.py", "tests/test_a.py", "tests/test_b.py"], [])
    assert mt.plan(sel, times, 60) == mt.plan(sel, times, 100)
    assert mt.plan(sel, None, 15) == mt.plan(sel, times, 100)
    # Even a suite estimated above the entire cap gets a chance to run.
    assert mt.plan({"tests/test_team_sh.py": "changed"}, None, 300) == (["tests/test_team_sh.py"], [])


def test_the_hard_timeout_is_the_cap(monkeypatch, tmp_path):
    """review m7-mergetests1 #2: the pytest call is killed at the cap (not twice it), the files in plan order, and a changed
    test_pc_shutdown.py runs in a call of its own with -k 'not san'."""
    monkeypatch.delenv("MERGETESTS_PYTEST", raising=False)
    assert mt.pytest_cmd(600)[2:8] == ["run", "--same-group", "--grace", "30", "--timeout", "640"]     # mml_temp's timeout is a backstop only
    monkeypatch.chdir(tmp_path)
    (tmp_path / "tests").mkdir()
    names = ["tests/test_a.py", "tests/test_b.py", "tests/test_pc_shutdown.py"]
    for f in names:
        (tmp_path / f).write_text("x\n")
    (tmp_path / "times.tsv").write_text("50\ttests/test_a.py\n5\ttests/test_b.py\n1\ttests/test_pc_shutdown.py\n")
    monkeypatch.setattr(mt, "changed_paths", lambda base: names)
    monkeypatch.setattr(mt, "git", lambda *a: "\0".join(names))
    calls = []
    monkeypatch.setattr(mt, "run_call", lambda cmd, t, *_: calls.append((cmd, t)) or (0, "", "", False, ""))
    assert mt.main(["--base", "B", "--cap", "300", "--times", "times.tsv"]) == 0
    assert len(calls) == 2
    t, t2 = calls[0][1], calls[1][1]
    assert float(calls[0][0][calls[0][0].index("--timeout") + 1]) == round(t + mt.BACKSTOP, 3)
    calls[:] = [c for c, _ in calls]
    # m7-orchharden1 (mergetests1fix review #1): the calls keep plan order: the cheapest (pc_shutdown, filtered) first, then b, a
    assert 299 <= t <= 300 and calls[0][-3:] == ["-k", "not san", "tests/test_pc_shutdown.py"]
    assert calls[1][-2:] == ["tests/test_b.py", "tests/test_a.py"] and "tests/test_pc_shutdown.py" not in calls[1]
    assert t2 <= 300
    # a filtered file between two plain ones: three calls, in plan order
    (tmp_path / "times.tsv").write_text("1\ttests/test_a.py\n5\ttests/test_pc_shutdown.py\n50\ttests/test_b.py\n")
    calls.clear()
    assert mt.main(["--base", "B", "--cap", "300", "--times", "times.tsv"]) == 0
    calls[:] = [c for c, _ in calls]
    assert [c[c.index("-rfE") + 1:] for c in calls] == [["tests/test_a.py"], ["-k", "not san", "tests/test_pc_shutdown.py"], ["tests/test_b.py"]]


def test_no_call_starts_once_the_shared_deadline_is_used_up(monkeypatch, tmp_path, capsys):
    """m7-orchharden1 (mergetests1fix review #2): a first call that returns after the cap leaves no time: the next call never starts
    (no one-second floor), the run fails through the timeout path; a call that starts gets the fractional seconds left."""
    monkeypatch.delenv("MERGETESTS_PYTEST", raising=False)
    monkeypatch.chdir(tmp_path)
    (tmp_path / "tests").mkdir()
    names = ["tests/test_a.py", "tests/test_pc_shutdown.py", "tests/test_b.py"]
    for f in names:
        (tmp_path / f).write_text("x\n")
    (tmp_path / "times.tsv").write_text("1\ttests/test_a.py\n5\ttests/test_pc_shutdown.py\n50\ttests/test_b.py\n")
    monkeypatch.setattr(mt, "changed_paths", lambda base: names)
    monkeypatch.setattr(mt, "git", lambda *a: "\0".join(names))
    clock = [1000.0]
    monkeypatch.setattr(mt.time, "monotonic", lambda: clock[0])
    calls = []

    def run(cmd, t, *_):
        calls.append((cmd, t))
        clock[0] += 599.75 if len(calls) == 1 else 0.5        # the first call leaves 0.25 s, the second uses it up
        return 0, "", "", False, ""
    monkeypatch.setattr(mt, "run_call", run)
    failed = tmp_path / "failed.txt"
    assert mt.main(["--base", "B", "--cap", "600", "--times", "times.tsv", "--failed", str(failed)]) == 1
    assert len(calls) == 2 and calls[1][1] == 0.25
    out = capsys.readouterr().out
    assert "mergetests: FAILED timeout: the 600 s cap was used up before tests/test_b.py started" in out and "passed" not in out
    assert failed.read_text() == "timeout: the 600 s cap was used up before tests/test_b.py started\n"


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
    install(r)
    shutil.copyfile(ROOT / "tools/branches.py", r / "tools/branches.py")
    shutil.copyfile(ROOT / "tools/gitrec.py", r / "tools/gitrec.py")       # mergetests.py --base-compare imports it
    (r / "config").mkdir(exist_ok=True)
    (r / "config/branches.yaml").write_text("integration: master\nrelease_1_0_tag: null\n")
    for f in ("mergetip.sh", "mergetests.py"):
        shutil.copyfile(ROOT / "tools/orch" / f, r / "tools/orch" / f)
    shutil.copytree(ROOT / "tools/orch/pytest_hook", r / "tools/orch/pytest_hook")     # -p mergetests_hook (m7-orchtool1fix)
    (r / ".venv/bin").mkdir(parents=True)
    py = r / ".venv/bin/python"
    py.write_text(f"#!/bin/sh\nexec '{sys.executable}' \"$@\"\n")
    py.chmod(0o755)
    (r / "configure.py").write_text("")
    (r / ".gitignore").write_text(".venv/\n.team/\n")
    (r / "include").mkdir()
    (r / "include/value.h").write_text("#define VALUE 1\n")
    (r / "include/other.h").write_text("#define OTHER 1\n")
    (r / "tests").mkdir(exist_ok=True)      # install() made it
    (r / "tests/test_value.py").write_text(
        "from pathlib import Path\n\n\ndef test_value():\n    assert '1' in (Path(__file__).parents[1] / 'include' / 'value.h').read_text()\n")
    git(r, "add", ".")
    git(r, "commit", "-qm", "init")
    fake = tmp_path / "fakebin"
    install_value_build_tools(fake)
    return r, fake, tmp_path


def lane(r, path, text):
    git(r, "checkout", "-q", "-b", "lane")
    (r / path).write_text(text)
    git(r, "commit", "-qam", "lane")
    tip = git(r, "rev-parse", "HEAD").strip()
    git(r, "checkout", "-q", "master")
    return tip


def mergetip(r, fake, tmp, tip, **env):
    e = dict(os.environ, PATH=f"{fake}:{os.environ['PATH']}")
    e.update({"MERGETESTS_PYTEST": f"{sys.executable} -m pytest --basetemp {tmp / 'bt'}", **env})
    return subprocess.run(["bash", "tools/orch/mergetip.sh", "lane", tip, "test"], cwd=r, env=e, text=True, capture_output=True,
                          stdin=subprocess.DEVNULL)


def test_a_failing_selected_test_aborts_the_merge(repo):
    """review m7-mergetests1 #1 and #4: real pytest fails one id; the merge is aborted (HEAD, index and
    tree as before), the id in the log and on the wake line. m7-mergebase1: the gate compares with BASE, so the test fails only in
    the tree with the lane's change (VALUE 2) and passes in the BASE worktree: a failure the tip adds."""
    r, fake, tmp = repo
    head = git(r, "rev-parse", "HEAD")
    res = mergetip(r, fake, tmp, lane(r, "include/value.h", "#define VALUE 2\n"))
    assert res.returncode == 1, res.stdout + res.stderr
    last = res.stdout.strip().splitlines()[-1]
    assert last.startswith("CHECK FAILED (") and "tests/test_value.py::test_value" in last and "nothing merged" in last, last
    assert git(r, "rev-parse", "HEAD") == head and not (r / ".git/MERGE_HEAD").exists()
    assert git(r, "status", "--porcelain") == "" and (r / "include/value.h").read_text() == "#define VALUE 1\n"
    log = (r / ".team/orch/mergetip.log").read_text()
    assert "mergetests: selected tests/test_value.py (names include/value.h)" in log
    assert "mergetests: FAILED vs BASE " in log and ": 1 new: tests/test_value.py::test_value; 0 shared" in log and last in log


def test_missing_private_base_build_refuses_shared_failure(repo):
    r, fake, tmp = repo
    (fake / "make").write_text("#!/bin/sh\nexit 0\n")
    (r / "tests/test_value.py").write_text("# include/value.h\ndef test_value():\n    assert False\n")
    git(r, "commit", "-qam", "inherited failure")
    head = git(r, "rev-parse", "HEAD")
    res = mergetip(r, fake, tmp, lane(r, "include/value.h", "#define VALUE 2\n"))
    assert res.returncode == 1 and "BASE make all did not create a private build" in res.stdout
    assert git(r, "rev-parse", "HEAD") == head


def test_a_failure_base_shares_merges(repo):
    """m7-mergebase1 (user ruling 2026-12-14): a selected test that fails at BASE as well (same job, same host) is no failure of
    the tip: the merge commits and the log names it as shared."""
    r, fake, tmp = repo
    (r / "tests/test_value.py").write_text("# include/value.h\ndef test_value():\n    assert False\n")
    git(r, "commit", "-qam", "inherited failure")
    res = mergetip(r, fake, tmp, lane(r, "include/value.h", "#define VALUE 2\n"))
    assert res.returncode == 0, res.stdout + res.stderr
    assert git(r, "log", "-1", "--format=%s").startswith("Merge lane at ")
    log = (r / ".team/orch/mergetip.log").read_text()
    assert "passed vs BASE " in log and ": 0 new; 1 shared: tests/test_value.py::test_value" in log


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


def test_over_the_cap_without_times_still_runs_and_refuses_failure(repo):
    r, fake, tmp = repo
    res = mergetip(r, fake, tmp, lane(r, "include/value.h", "#define VALUE 2\n"), MERGETESTS_CAP="5")
    assert res.returncode == 1, res.stdout + res.stderr
    assert "mergetests: selected tests/test_value.py" in (r / ".team/orch/mergetip.log").read_text()


def test_a_bare_timeout_is_inconclusive_but_a_failure_before_it_fails(monkeypatch, tmp_path):
    """t193/t194 2026-11-20: a run killed at the cap with no FAILED line refuses the merge;
    a FAILED line seen before the timeout still fails the merge."""
    monkeypatch.chdir(tmp_path)
    (tmp_path / "tests").mkdir()
    (tmp_path / "tests/test_a.py").write_text("x\n")
    monkeypatch.setattr(mt, "changed_paths", lambda base: ["tests/test_a.py"])
    monkeypatch.setattr(mt, "git", lambda *a: "tests/test_a.py")
    out = {"stdout": ""}
    monkeypatch.setattr(mt, "run_call", lambda cmd, t, *_: (124, out["stdout"], "", False, ""))
    assert mt.main(["--base", "B", "--cap", "60", "--failed", str(tmp_path / "f")]) == 1
    assert (tmp_path / "f").read_text().startswith("cut off running")
    out["stdout"] = "FAILED tests/test_a.py::test_x - assert 0\n"
    assert mt.main(["--base", "B", "--cap", "60", "--failed", str(tmp_path / "f")]) == 1
    assert "tests/test_a.py::test_x" in (tmp_path / "f").read_text()


# --- at the cap: SIGINT first, the running test named, a failure before the cap fails (m7-orchtool1) ---------------------------
FAKE_SLOW = """#!/usr/bin/env python3
import signal, sys, time
marks = sys.argv[1]
def stop(*_):
    print("!!! KeyboardInterrupt !!!", flush=True)
    open(marks, "a").write("teardown\\n")     # pytest's finally and fixture teardown run here
    sys.exit(2)
if {ignore}:
    signal.signal(signal.SIGINT, signal.SIG_IGN)
else:
    signal.signal(signal.SIGINT, stop)
print({progress!r}, flush=True)
open({ready!r}, "w").close()
time.sleep(600)
"""


def one_file(monkeypatch, tmp_path):
    monkeypatch.chdir(tmp_path)
    (tmp_path / "tests").mkdir()
    (tmp_path / "tests/test_a.py").write_text("x\n")
    (tmp_path / ".team/orch").mkdir(parents=True)
    (tmp_path / ".team/orch/pytest-times.tsv").write_text("0.1\ttests/test_a.py\n")     # fits the 1 s cap
    monkeypatch.setattr(mt, "changed_paths", lambda base: ["tests/test_a.py"])
    monkeypatch.setattr(mt, "git", lambda *a: "tests/test_a.py")


def fake_slow(monkeypatch, tmp_path, progress, ignore=False):
    """A fake pytest that hangs after PROGRESS. The cap begins once it has armed its handler and printed (ready_clock)."""
    fp, ready = tmp_path / "fakepytest", tmp_path / "ready"
    fp.write_text(FAKE_SLOW.format(progress=progress, ignore=ignore, ready=str(ready)))
    ready_clock.popen_ready(monkeypatch, mt, lambda env: ready.exists())
    fp.chmod(0o755)
    marks = tmp_path / "marks"
    monkeypatch.setenv("MERGETESTS_PYTEST", f"{sys.executable} {fp} {marks}")
    return marks


def test_the_cap_sends_sigint_first_and_names_the_running_test(monkeypatch, tmp_path, capsys):
    """t232 2026-11-21: at the cap the pytest call gets SIGINT (its teardown runs: the marker), and the INCONCLUSIVE line names the
    test that was running; no failure was seen, the merge is refused."""
    one_file(monkeypatch, tmp_path)
    marks = fake_slow(monkeypatch, tmp_path, "tests/test_a.py::test_ok PASSED  [ 50%]\ntests/test_a.py::test_shift ")
    assert mt.main(["--base", "B", "--cap", "1", "--failed", str(tmp_path / "f")]) == 1
    out = capsys.readouterr().out
    assert "mergetests: INCONCLUSIVE timeout after" in out and "running: tests/test_a.py::test_shift;" in out, out
    assert marks.read_text() == "teardown\n" and (tmp_path / "f").read_text().startswith("cut off running")


def test_a_failure_before_the_cap_fails_the_run(monkeypatch, tmp_path, capsys):
    """t232: pytest printed F for a test and the cap cut the run before the summary: FAILED with that id, not INCONCLUSIVE."""
    one_file(monkeypatch, tmp_path)
    fake_slow(monkeypatch, tmp_path, "tests/test_a.py::test_bad FAILED  [ 50%]\ntests/test_a.py::test_slow ")
    assert mt.main(["--base", "B", "--cap", "1", "--failed", str(tmp_path / "f")]) == 1
    out = capsys.readouterr().out
    assert "INCONCLUSIVE" not in out and "mergetests: FAILED tests/test_a.py::test_bad" in out
    assert "running: tests/test_a.py::test_slow" in out
    assert (tmp_path / "f").read_text() == "tests/test_a.py::test_bad\n"


def test_quiet_progress_f_before_the_cap_fails(monkeypatch, tmp_path, capsys):
    one_file(monkeypatch, tmp_path)
    fake_slow(monkeypatch, tmp_path, "tests/test_a.py ..F.")
    assert mt.main(["--base", "B", "--cap", "1"]) == 1
    assert "mergetests: FAILED tests/test_a.py showed F before the cap" in capsys.readouterr().out


def test_a_call_that_ignores_sigint_is_killed_after_the_grace(monkeypatch, tmp_path, capsys):
    one_file(monkeypatch, tmp_path)
    monkeypatch.setattr(mt, "GRACE", 0.5)
    marks = fake_slow(monkeypatch, tmp_path, "tests/test_a.py::test_stuck ", ignore=True)
    clock = ready_clock.StepClock()  # measure grace polls without host scheduling delays
    monkeypatch.setattr(mt, "time", clock)
    started, killpg = mt.subprocess.Popen, mt.os.killpg          # returns when the fake is up
    sent, waits = [], []

    def timed_popen(*args, **kwargs):
        assert not waits, "unexpected second launch"
        child = started(*args, **kwargs)
        wait = child.wait

        def record_wait(timeout=None):
            waits.append(timeout)
            return wait(timeout)

        child.wait = record_wait
        return child

    def record_signal(pgid, sig):
        if sig in (signal.SIGINT, signal.SIGKILL):
            sent.append((pgid, sig, clock.monotonic()))
        return killpg(pgid, sig)

    monkeypatch.setattr(mt.subprocess, "Popen", timed_popen, raising=False)      # mergetests' own view only
    monkeypatch.setattr(mt.os, "killpg", record_signal)
    assert mt.main(["--base", "B", "--cap", "1"]) == 1
    assert [sig for _, sig, _ in sent] == [signal.SIGINT, signal.SIGKILL]
    assert sent[0][0] == sent[1][0]
    assert waits[0] == 1 and sent[0][2] == 0
    assert 0.5 <= sent[1][2] - sent[0][2] < 0.6 and not marks.exists()
    assert "running: tests/test_a.py::test_stuck;" in capsys.readouterr().out


def test_progress_parsing():
    out = ("tests/test_a.py::test_x PASSED   [ 33%]\ntests/test_a.py::test_y ERROR   [ 66%]\n"
           "tests/test_b.py::test_z[p-1] \n!!! KeyboardInterrupt !!!\n")
    assert mt.progress(out) == (["tests/test_a.py::test_y"], "tests/test_b.py::test_z[p-1]")
    assert mt.progress("tests/test_a.py::test_x PASSED\n") == ([], None)
    assert mt.progress("E       assert 0\n..s.\n") == ([], None)


# m7-sigintflake1 (r1 review P2 #1): the SIGINT fixtures wait on an event, never a sleep. CPython runs a Python signal handler only
# between bytecodes, so a SIGINT landing after the last check but before a blocking sleep went unseen until that sleep ended (167 of
# 400 runs beside CPU hogs overran the 30 s ceiling, MJS 261218-011509-af6f4e). Here the C-level handler also writes a byte to a
# non-blocking wakeup pipe (signal.set_wakeup_fd), installed before the child reports `up`, and the child blocks in select() on that
# pipe: a SIGINT that arrives before select() leaves its byte in the pipe, so select() returns at once. The ceiling is the select()
# timeout: the child then leaves NO_SIGINT in its marks file, and `assert_ended` puts the file's whole text in the failure.
# The parent reads `up` with a 30 s ceiling (select, then readline).
ARM = "import os, select\n_r, _w = os.pipe()\nos.set_blocking(_w, False)\nsignal.set_wakeup_fd(_w)\n"
NO_SIGINT = "no SIGINT came within {:g} s"


def wait_sigint(marks, limit=ready_clock.GUARD):
    """The child's wait, as source: MARKS says so when LIMIT runs out."""
    return f"if not select.select([_r], [], [], {limit})[0]:\n    open({str(marks)!r}, 'w').write({NO_SIGINT.format(limit)!r})\n    sys.exit(1)\n"


def assert_ended(status, marks, want):
    """Exit STATUS and the child's own words are WANT. The words stand in the message in full: pytest shortens the values it compares."""
    said = marks.read_text() if marks.exists() else "(nothing)"
    assert (status, said) == want, f"exit {status}, and the child wrote: {said}"


def wait_up(p):
    """The child's `up` line (its SIGINT handler and wakeup pipe are in place), read with the 30 s ceiling."""
    assert select.select([p.stdout], [], [], 30)[0], "the child did not report `up` within 30 s"
    return p.stdout.readline().strip()


def test_mml_temp_forwards_sigint_with_the_grace(tmp_path):
    """mml_temp run --grace: a forwarded SIGINT reaches the command, which gets the grace to finish its teardown."""
    script = tmp_path / "child.py"
    marks = tmp_path / "marks"
    script.write_text("import signal, sys, time\n"
                      f"def stop(*_):\n    time.sleep(5)\n    open({str(marks)!r}, 'w').write('done')\n    sys.exit(3)\n"
                      + ARM + "signal.signal(signal.SIGINT, stop)\nprint('up', flush=True)\n" + wait_sigint(marks))
    env = dict(os.environ, MML_TMPDIR=str(tmp_path / "root"))
    p = subprocess.Popen([sys.executable, str(ROOT / "tools/mml_temp.py"), "run", "--grace", f"{ready_clock.GUARD:g}", "pc", sys.executable, str(script)],
                         stdout=subprocess.PIPE, text=True, env=env, start_new_session=True)
    assert wait_up(p) == "up"
    os.killpg(p.pid, __import__("signal").SIGINT)
    assert_ended(p.wait(timeout=2 * ready_clock.GUARD), marks, (130, "done"))       # a 5 s teardown: past the old fixed 4 s, inside the grace


# --- m7-orchtool1fix: node ids with spaces (review P2 #2), one supervisor for the pytest group (review P2 #3) ----------------------
SPACED = "tests/test_s.py::test_x[MML Coder]"


def test_progress_reads_node_ids_with_spaces():
    out = f"{SPACED} FAILED   [ 50%]\ntests/test_s.py::test_y[MML Coder] \n"
    assert mt.progress(out) == ([SPACED], "tests/test_s.py::test_y[MML Coder]")
    assert mt.FAILED.findall(f"FAILED {SPACED} - assert 0\nERROR tests/test_s.py - ImportError\n") == [SPACED, "tests/test_s.py"]
    events = "".join(__import__("json").dumps(e) + "\n" for e in
                     (["start", SPACED], ["failed", SPACED], ["finish", SPACED], ["start", "tests/test_s.py::test_y[MML Coder]"]))
    assert mt.progress("", events + '["sta') == ([SPACED], "tests/test_s.py::test_y[MML Coder]")


def test_a_spaced_failure_before_the_cap_fails(monkeypatch, tmp_path, capsys):
    """The review's probe: a -v FAILED line for `[MML Coder]`, then the next test starts, then the cap: FAILED, not INCONCLUSIVE."""
    one_file(monkeypatch, tmp_path)
    fake_slow(monkeypatch, tmp_path, f"{SPACED} FAILED  [ 50%]\ntests/test_s.py::test_y[MML Coder] ")
    assert mt.main(["--base", "B", "--cap", "1", "--failed", str(tmp_path / "f")]) == 1
    out = capsys.readouterr().out
    assert "INCONCLUSIVE" not in out and f"mergetests: FAILED {SPACED}" in out
    assert "running: tests/test_s.py::test_y[MML Coder])" in out and (tmp_path / "f").read_text() == SPACED + "\n"


def real_pytest_dir(monkeypatch, tmp_path, test_text):
    """TMP_PATH as a repo root for the default command (tools/mml_temp.py, .venv/bin/python -m pytest) with one test file."""
    monkeypatch.delenv("MERGETESTS_PYTEST", raising=False)
    monkeypatch.setenv("MML_TMPDIR", str(tmp_path / "mmltmp"))
    one_file(monkeypatch, tmp_path)
    (tmp_path / "tools").symlink_to(ROOT / "tools")
    (tmp_path / ".venv").symlink_to(ROOT / ".venv")
    (tmp_path / "tests/test_a.py").write_text(test_text)


def test_real_pytest_hooks_name_a_spaced_failure_and_the_spaced_running_test(monkeypatch, tmp_path, capsys):
    """The default command with pytest's report hooks (-p mergetests_hook): the failed `[MML Coder]` case is the failure id and the
    `[MML Coder]` case running at the cap is named."""
    real_pytest_dir(monkeypatch, tmp_path, "import time\nimport pytest\n\n\n"
                    "@pytest.mark.parametrize('who', ['MML Coder'], ids=['MML Coder'])\ndef test_x(who):\n    assert who == 'x'\n\n\n"
                    "@pytest.mark.parametrize('who', ['MML Coder'], ids=['MML Coder'])\ndef test_y(who):\n    time.sleep(600)\n")
    monkeypatch.setattr(mt, "GRACE", 5.0)
    ready_clock.popen_ready(monkeypatch, mt, ready_clock.started_nodes("tests/test_a.py::test_y[MML Coder]"))
    assert mt.main(["--base", "B", "--cap", "8", "--failed", str(tmp_path / "f")]) == 1
    out = capsys.readouterr().out
    assert "INCONCLUSIVE" not in out and "mergetests: FAILED tests/test_a.py::test_x[MML Coder]" in out, out[-3000:]
    assert "running: tests/test_a.py::test_y[MML Coder])" in out
    assert (tmp_path / "f").read_text() == "tests/test_a.py::test_x[MML Coder]\n"


STUCK = """import os, signal, sys, time
signal.signal(signal.SIGINT, signal.SIG_IGN)
print("tests/test_a.py::test_stuck ", flush=True)
os.close(1)
os.close(2)
open(sys.argv[1] + ".new", "w").write(str(os.getpid()))
os.rename(sys.argv[1] + ".new", sys.argv[1])
time.sleep(600)
"""


def dead(pid):
    try:
        return Path(f"/proc/{pid}/stat").read_text().rsplit(")", 1)[1].split()[0] == "Z"
    except FileNotFoundError:
        return True


@pytest.mark.parametrize("late", [0, 4])        # 4: the child's first word comes after the cap and the wrapper's own backstop
def test_the_cap_returns_only_once_the_pytest_group_is_gone(monkeypatch, tmp_path, late):
    """The review's probe: the real launcher (pytest_cmd's mml_temp wrapper) and a child that ignores SIGINT and closes its output.
    run_call returned (-9, ..., True) while that child slept on in a group of its own; now the child is gone when it returns."""
    real_pytest_dir(monkeypatch, tmp_path, "x\n")
    monkeypatch.setattr(mt, "GRACE", 1.0)
    monkeypatch.setattr(mt, "BACKSTOP", 1.0)
    (tmp_path / "stuck.py").write_text(f"import time\ntime.sleep({late})\n" + STUCK)
    pidfile = tmp_path / "pid"
    ready_clock.popen_ready(monkeypatch, mt, lambda env: pidfile.exists())
    cmd = mt.pytest_cmd(1.0)
    cmd = [*cmd[:cmd.index("pytest") + 1], sys.executable, str(tmp_path / "stuck.py"), str(pidfile)]
    rc, out, _, capped, _ = mt.run_call(cmd, 1.0)
    pid = int(pidfile.read_text())
    try:
        assert capped and "tests/test_a.py::test_stuck" in out
        assert dead(pid), "the SIGINT-ignoring child outlived run_call"
    finally:
        if not dead(pid):
            os.kill(pid, __import__("signal").SIGKILL)


def test_mml_temp_same_group_does_not_forward_a_second_sigint(tmp_path):
    """--same-group: the caller's group SIGINT reaches the command once (a forwarded second one cuts pytest's teardown short); the
    wrapper waits for it and exits 130."""
    script = tmp_path / "child.py"
    marks = tmp_path / "marks"
    script.write_text("import signal, sys, time\nn = []\n"
                      f"def stop(*_):\n    n.append(1)\n    time.sleep(1)\n    open({str(marks)!r}, 'w').write(str(len(n)))\n"
                      "    sys.exit(3)\n"
                      + ARM + "signal.signal(signal.SIGINT, stop)\nprint('up', flush=True)\n" + wait_sigint(marks))
    env = dict(os.environ, MML_TMPDIR=str(tmp_path / "root"))
    p = subprocess.Popen([sys.executable, str(ROOT / "tools/mml_temp.py"), "run", "--same-group", "pc", sys.executable, str(script)],
                         stdout=subprocess.PIPE, text=True, env=env, start_new_session=True)
    assert wait_up(p) == "up"
    os.killpg(p.pid, __import__("signal").SIGINT)
    assert_ended(p.wait(timeout=ready_clock.GUARD), marks, (130, "1"))


@pytest.mark.parametrize("test", [test_mml_temp_forwards_sigint_with_the_grace, test_mml_temp_same_group_does_not_forward_a_second_sigint])
def test_a_sigint_later_than_the_childs_ceiling_fails_in_its_words(tmp_path, monkeypatch, test):
    """The control: the child waits 0.3 s, the SIGINT is sent when that time has run out."""
    real_wait, real_up = wait_sigint, wait_up
    monkeypatch.setitem(globals(), "wait_sigint", lambda marks: real_wait(marks, 0.3))

    def late(p):
        up = real_up(p)
        ready_clock.wait_ready(lambda: p.poll() is not None)            # the child is gone, and its wrapper with it
        monkeypatch.setattr(os, "killpg", lambda *a: None)              # nobody is left to send it to
        return up
    monkeypatch.setitem(globals(), "wait_up", late)
    with pytest.raises(AssertionError, match="^exit 1, and the child wrote: " + re.escape(NO_SIGINT.format(0.3))):
        test(tmp_path)


# --- m7-sigintflake1fix1 (r1 review P2 #2): a traceback is chosen by the whole node id, file included -------------------------------
A_BAD, B_BAD = "tests/test_a.py::test_bad", "tests/test_b.py::test_bad"
TWO_FILES = """=================================== FAILURES ===================================
___________________________ test_bad ___________________________
    def test_bad():
>       assert 1 == 2
E       assert 1 == 2

tests/test_a.py:2: AssertionError
___________________________ test_bad ___________________________
    def test_bad():
>       assert 3 == 4
E       assert 3 == 4

tests/test_b.py:2: AssertionError
=========================== short test summary info ============================
"""


def tb_blocks(out):
    """{node: its printed traceback lines} from print_tracebacks' output (a note line counts as the block's only line)."""
    blocks, cur = {}, None
    for line in out.splitlines():
        if not line.startswith(mt.TB_PREFIX):
            continue
        body = line[len(mt.TB_PREFIX):]
        m = re.match(r"traceback of (tests/\S+?)(?: \(|:$|: )", body)
        if m:
            cur = m.group(1)
            blocks[cur] = [body]
        elif cur:
            blocks[cur].append(body)
    return {k: "\n".join(v) for k, v in blocks.items()}


def test_same_named_failures_in_two_files_get_their_own_text_sections():
    got = mt.failure_sections(TWO_FILES, [A_BAD, B_BAD])
    assert "assert 1 == 2" in got[A_BAD] and "assert 3 == 4" not in got[A_BAD]
    assert "assert 3 == 4" in got[B_BAD] and "assert 1 == 2" not in got[B_BAD]


def test_only_the_file_changes_and_the_section_is_no_longer_selected():
    """Contract (a): the file is part of the key. tests/test_c.py::test_bad has the same title but neither section is its file's."""
    amb = {}
    assert mt.failure_sections(TWO_FILES, ["tests/test_c.py::test_bad"], amb) == {}
    assert "2 section(s) titled `test_bad`, 0 tied to tests/test_c.py" in amb["tests/test_c.py::test_bad"]


def test_shared_and_new_pair_prints_the_new_nodes_own_traceback(capsys):
    """The review's BASE case: a::test_bad is shared with BASE (first in the output), b::test_bad is new; the verdict's traceback is
    b's assertion, not a's."""
    mt.print_tracebacks(TWO_FILES, [B_BAD])
    got = tb_blocks(capsys.readouterr().out)
    assert set(got) == {B_BAD} and "assert 3 == 4" in got[B_BAD] and "assert 1 == 2" not in got[B_BAD]


def test_an_ambiguous_or_mismatched_section_is_said_never_attributed(capsys):
    """Two sections of one title with no location lines: neither is tied, AMBIGUOUS. A lone section naming another file only: not
    this node's, AMBIGUOUS. A lone section naming no file: no file identity, AMBIGUOUS too (m7-sigintflake1fix2)."""
    bare = TWO_FILES.replace("tests/test_a.py:2: AssertionError\n", "").replace("tests/test_b.py:2: AssertionError\n", "")
    mt.print_tracebacks(bare, [A_BAD])
    out = capsys.readouterr().out
    assert f"traceback of {A_BAD}: AMBIGUOUS in the TIP output (2 section(s) titled `test_bad`, 0 tied" in out
    assert "assert" not in out
    lone_b = TWO_FILES[:TWO_FILES.index("___________________________ test_bad", 100)].replace("tests/test_a.py", "tests/test_b.py")
    mt.print_tracebacks(lone_b + "=== x ===\n", [A_BAD])
    out = capsys.readouterr().out
    assert "AMBIGUOUS" in out and "files named: tests/test_b.py" in out and "assert 1 == 2" not in out
    lone_bare = TWO_FILES[:TWO_FILES.index("___________________________ test_bad", 100)].replace("tests/test_a.py:2: AssertionError\n", "")
    mt.print_tracebacks(lone_bare + "=== x ===\n", [A_BAD])
    out = capsys.readouterr().out
    assert f"traceback of {A_BAD}: AMBIGUOUS in the TIP output (1 section(s) titled `test_bad`, 0 tied to tests/test_a.py" in out
    assert "no file identity" in out and "assert 1 == 2" not in out


# m7-sigintflake1fix2 (fix1 review P2): one location-free `test_bad` section, really a's (assert 1 == 2), with every location line
# dropped. The file alone decides nothing: neither node may take it.
LONE_BARE = (TWO_FILES[:TWO_FILES.index("___________________________ test_bad", 100)]
             .replace("tests/test_a.py:2: AssertionError\n", "") + "=== x ===\n")


def test_a_location_free_section_is_ambiguous_whichever_file_is_asked(capsys):
    """Contract (a)/(b): one section, only the requested file varies (a, then b); each is AMBIGUOUS, none gets a's text."""
    assert not mt.LOCATION.findall(LONE_BARE) and "assert 1 == 2" in LONE_BARE
    for node in (A_BAD, B_BAD):
        amb = {}
        assert mt.failure_sections(LONE_BARE, [node], amb) == {}
        assert "no file identity" in amb[node]
        mt.print_tracebacks(LONE_BARE, [node])
        out = capsys.readouterr().out
        assert f"traceback of {node}: AMBIGUOUS in the TIP output" in out and "assert 1 == 2" not in out


def test_a_location_free_section_goes_to_neither_of_two_requested_nodes(capsys):
    """The review's two-node case: both a::test_bad and b::test_bad failed, one location-free section survives; both are said
    AMBIGUOUS, neither printed, the section never shared."""
    amb = {}
    assert mt.failure_sections(LONE_BARE, [A_BAD, B_BAD], amb) == {} and set(amb) == {A_BAD, B_BAD}
    mt.print_tracebacks(LONE_BARE, [A_BAD, B_BAD])
    out = capsys.readouterr().out
    got = tb_blocks(out)
    assert set(got) == {A_BAD, B_BAD}
    assert all("AMBIGUOUS" in got[n] and "no file identity" in got[n] for n in (A_BAD, B_BAD))
    assert "assert 1 == 2" not in out


def test_the_hooks_records_win_and_are_keyed_by_node_id(capsys):
    """Structured records: each node id its own text, whatever the output's sections say; phases joined in order; a torn, foreign
    or malformed line is skipped; a node with no record falls back to the text (and is said when missing)."""
    ev = "".join(json.dumps(e) + "\n" for e in (
        ["start", A_BAD], ["failed", A_BAD], ["traceback", [A_BAD, "call", "E   assert 1 == 2\n"]],
        ["traceback", [B_BAD, "call", "E   assert 3 == 4"]], ["traceback", [B_BAD, "teardown", "E   RuntimeError: td"]],
        ["traceback", "not a list"], ["traceback", [A_BAD, "call"]], ["peak", [1, 2]])) + '["traceback", ["tests/te'
    tbs = mt.hook_tracebacks(ev)
    r = mt.TB_RULE
    assert tbs == {A_BAD: f"{r} {A_BAD} (call) {r}\nE   assert 1 == 2",
                   B_BAD: f"{r} {B_BAD} (call) {r}\nE   assert 3 == 4\n{r} {B_BAD} (teardown) {r}\nE   RuntimeError: td"}
    swapped = TWO_FILES.replace("assert 1 == 2", "SWAP").replace("assert 3 == 4", "assert 1 == 2").replace("SWAP", "assert 3 == 4")
    mt.print_tracebacks(swapped, [A_BAD, B_BAD, "tests/test_gone.py::test_bad"], tbs)
    got = tb_blocks(capsys.readouterr().out)
    assert got[A_BAD].endswith("E   assert 1 == 2") and "3 == 4" not in got[A_BAD]
    assert "RuntimeError: td" in got[B_BAD] and "1 == 2" not in got[B_BAD]
    assert "AMBIGUOUS" in got["tests/test_gone.py::test_bad"]          # no record, and the text's two test_bad sections are not its file's


def test_real_pytest_two_files_same_name_each_traceback_its_own(monkeypatch, tmp_path, capsys):
    """End to end with the default command and the hook: two files each fail a test_bad with a different assertion; each verdict
    traceback holds its own file's assertion only."""
    real_pytest_dir(monkeypatch, tmp_path, "def test_bad():\n    assert 1 == 2\n")
    (tmp_path / "tests/test_b.py").write_text("def test_bad():\n    assert 3 == 4\n")
    (tmp_path / ".team/orch/pytest-times.tsv").write_text("0.1\ttests/test_a.py\n0.1\ttests/test_b.py\n")
    monkeypatch.setattr(mt, "changed_paths", lambda base: ["tests/test_a.py", "tests/test_b.py"])
    monkeypatch.setattr(mt, "git", lambda *a: "tests/test_a.py\0tests/test_b.py")            # `git ls-files -z`
    assert mt.main(["--base", "B", "--cap", "60", "--failed", str(tmp_path / "f")]) == 1
    out = capsys.readouterr().out
    got = tb_blocks(out)
    assert "assert 1 == 2" in got[A_BAD] and "3 == 4" not in got[A_BAD], out[-3000:]
    assert "assert 3 == 4" in got[B_BAD] and "1 == 2" not in got[B_BAD], out[-3000:]


# --- m7-orchtool1fix2 (review P2 #2): the text fallback reads a node id up to its outcome word ---------------------------------------
NESTED = "tests/test_s.py::test_x[a[b]c]"


def test_progress_reads_a_bracket_inside_the_parameter_id():
    out = f"{NESTED} FAILED [ 50%]\ntests/test_s.py::test_y[a] PASSED [ 75%]\ntests/test_s.py::test_z[q[r]s t] \n"
    assert mt.progress(out) == ([NESTED], "tests/test_s.py::test_z[q[r]s t]")
    assert mt.progress("tests/test_s.py::test_x[a PASSED] FAILED [ 50%]\n") == (["tests/test_s.py::test_x[a PASSED]"], None)
    assert mt.FAILED.findall(f"FAILED {NESTED} - assert 0\n") == [NESTED]


def test_a_progress_line_the_parser_cannot_read_is_a_failure():
    bad, running = mt.progress("tests/test_s.py::test_x[a] FAILED oops\ntests/test_s.py::test_y \n")
    assert bad == ["unreadable progress line: tests/test_s.py::test_x[a] FAILED oops"] and running == "tests/test_s.py::test_y"
    bad, running = mt.progress("tests/test_s.py::test_x \ntests/test_s.py::test_y \n")      # a start whose outcome never came
    assert bad == ["unreadable progress line: tests/test_s.py::test_x"] and running == "tests/test_s.py::test_y"


def test_a_nested_bracket_failure_before_the_cap_fails(monkeypatch, tmp_path, capsys):
    """The review's probe: a progress-only override prints `test_x[a[b]c] FAILED [ 50%]`, starts a second test and reaches the cap
    before any summary: FAILED with the whole id, not INCONCLUSIVE."""
    one_file(monkeypatch, tmp_path)
    fake_slow(monkeypatch, tmp_path, f"{NESTED} FAILED [ 50%]\ntests/test_s.py::test_y ")
    assert mt.main(["--base", "B", "--cap", "1", "--failed", str(tmp_path / "f")]) == 1
    out = capsys.readouterr().out
    assert "INCONCLUSIVE" not in out and f"mergetests: FAILED {NESTED}" in out and "running: tests/test_s.py::test_y)" in out, out
    assert (tmp_path / "f").read_text() == NESTED + "\n"


def test_an_unreadable_line_under_the_cap_fails(monkeypatch, tmp_path, capsys):
    one_file(monkeypatch, tmp_path)
    fake_slow(monkeypatch, tmp_path, "tests/test_s.py::test_x[a] FAILED ???\ntests/test_s.py::test_y ")
    assert mt.main(["--base", "B", "--cap", "1"]) == 1
    out = capsys.readouterr().out
    assert "INCONCLUSIVE" not in out and "mergetests: FAILED unreadable progress line: tests/test_s.py::test_x[a] FAILED ???" in out


def test_an_unknown_outcome_stays_unreadable_whatever_follows():
    """m7-orchtool1fix3 (review P2 #4): `test_x UNKNOWN [ 50%]` became the pending line and the next completion cleared it."""
    unknown = "tests/test_s.py::test_x UNKNOWN [ 50%]"
    assert mt.progress(f"{unknown}\ntests/test_s.py::test_y PASSED [ 75%]\n") == ([f"unreadable progress line: {unknown}"], None)
    assert mt.progress(f"{unknown}\n") == ([f"unreadable progress line: {unknown}"], None)            # alone: not the running test
    assert mt.progress("tests/test_s.py::test_x \ntests/test_s.py::test_y PASSED [ 75%]\n")[0] == [
        "unreadable progress line: tests/test_s.py::test_x"]                                         # a start a completion follows


@pytest.mark.parametrize("tail", ["\ntests/test_s.py::test_y PASSED [ 75%]\n", "\n"])
def test_an_unknown_outcome_under_the_cap_fails(monkeypatch, tmp_path, capsys, tail):
    """The review's capped probes, no hook events: the unknown line followed by a completion, and the unknown line alone."""
    one_file(monkeypatch, tmp_path)
    fake_slow(monkeypatch, tmp_path, "tests/test_s.py::test_x UNKNOWN [ 50%]" + tail)
    assert mt.main(["--base", "B", "--cap", "1"]) == 1
    out = capsys.readouterr().out
    assert "INCONCLUSIVE" not in out and "mergetests: FAILED unreadable progress line: tests/test_s.py::test_x UNKNOWN [ 50%]" in out, out


# --- m7-orchtool2: the carried gaps (m7-orchtool1fix3 review P2 #3, m7-orchtool1fix review P3 #3) -----------------------------------
def test_the_running_line_must_be_a_bare_node_id():
    """Review P2 #3: a final `test_x UNKNOWN` (or a torn `UNKNOWN [ 50%`) was taken for the running test."""
    for line in ("tests/test_s.py::test_x UNKNOWN", "tests/test_s.py::test_x UNKNOWN [ 50%", "tests/test_s.py::test_x[a [ 50%",
                 "tests/test_s.py::test_x[a] b", "tests/test_s.py::test_x[a]]"):
        assert mt.progress(line + "\n") == ([f"unreadable progress line: {line}"], None), line
    for line in ("tests/test_s.py::test_x", "tests/test_s.py::test_x[MML Coder]", "tests/test_s.py::test_x[q[r]s t]",
                 "tests/test_s.py::TestA::test_x[a PASSED]"):
        assert mt.progress(line + " \n") == ([], line), line
    # the hook's running id counts as is, even when the text alone would not read as one
    odd = "tests/test_s.py::test_x[a] [b]"
    assert mt.progress(odd + "\n", json.dumps(["start", odd]) + "\n") == ([], odd)


@pytest.mark.parametrize("line", ["tests/test_s.py::test_x UNKNOWN", "tests/test_s.py::test_x UNKNOWN [ 50%"])
def test_a_final_unreadable_line_under_the_cap_fails(monkeypatch, tmp_path, capsys, line):
    """The review's capped probes, no hook events: the final line with an unknown outcome, and the same line torn."""
    one_file(monkeypatch, tmp_path)
    fake_slow(monkeypatch, tmp_path, line)
    assert mt.main(["--base", "B", "--cap", "1"]) == 1
    out = capsys.readouterr().out
    assert "INCONCLUSIVE" not in out and f"mergetests: FAILED unreadable progress line: {line}" in out, out


ZOMBIE_GROUP = """import os, sys, time
r, w = os.pipe()
if os.fork() == 0:                       # M: forks Z inside the leader's group, then leaves the group (or not) and never reaps
    z = os.fork()
    if z == 0:
        os._exit(0)                      # Z: exits at once and stays a zombie of M, in the leader's group
    os.waitid(os.P_PID, z, os.WEXITED | os.WNOWAIT)   # Z has exited (state Z) before anyone looks; WNOWAIT leaves it unreaped
    if sys.argv[2] == "leave":
        os.setpgid(0, 0)
    with open(sys.argv[1], "w") as f:
        f.write(f"{os.getpid()} {z}")
    os.write(w, b"x")
    time.sleep(600)
    os._exit(0)
os.read(r, 1)
"""


def test_the_group_wait_skips_a_zombie_but_waits_for_a_live_member(tmp_path, monkeypatch):
    """Review P3 #3: the leader gone and one unreaped member in state Z kept group_alive true, and the wait with no limit hung.
    A zombie member is no live member; a live member still holds the wait.
    m7-flakefix1: group_alive and wait_group read a /proc view that holds only the fake's own processes (links to their real
    /proc entries). On the whole host's /proc an unrelated process that exits mid-scan makes the census lost (41% of censuses idle,
    ~80% under the pinned-contention recipe), so the fail-closed rule (two lossless censuses in a row) sometimes did not settle in
    CENSUS_TRIES and group_alive stayed true (the t349 merge checks of 2026-11-24 11:50 and 12:18). The lost-census rule has its own
    tests (harden2 row 3 #2, harden3 row 1 #3); the real-/proc census of the group is still checked through group_members."""
    (tmp_path / "z.py").write_text(ZOMBIE_GROUP)
    real_census = mt.group_census
    for mode, alive in (("leave", False), ("stay", True)):
        pidf = tmp_path / f"m-{mode}"
        p = subprocess.Popen([sys.executable, str(tmp_path / "z.py"), str(pidf), mode], start_new_session=True)
        p.wait(timeout=ready_clock.GUARD)
        m, z = map(int, pidf.read_text().split())
        try:
            def settled(members):                   # Z a zombie member; M a live member only when it stayed
                return members is not None and members.get(z) == "Z" and set(members) == ({z} if mode == "leave" else {z, m}) \
                    and (mode == "leave" or members[m] in ("S", "R"))
            members = mt.group_members(p.pid)       # the whole host's /proc
            assert settled(members), members
            view = tmp_path / f"proc-{mode}"
            view.mkdir()
            for pid in (m, z):
                (view / str(pid)).symlink_to(f"/proc/{pid}")
            members, lost = real_census(p.pid, str(view))
            assert settled(members) and not lost, (members, lost)
            monkeypatch.setattr(mt, "group_census", lambda pgid, proc="/proc": real_census(pgid, str(view)))
            assert mt.group_alive(p) is alive
            assert mt.wait_group(p, 0.5) is (not alive)
        finally:
            monkeypatch.setattr(mt, "group_census", real_census)
            os.kill(m, __import__("signal").SIGKILL)


def test_harden2_row3_2_a_member_lost_mid_scan_keeps_the_group_live(tmp_path, monkeypatch):
    """Carried row 3 #2 (m7-orchtool2 review P2 #2): the only member at the /proc listing forked a replacement and was reaped before
    its stat was read; group_alive returned false with the replacement live. A scan that loses a candidate while the signal probe
    still finds the group is no proof the group is gone: retry, and keep it live while the census never settles."""
    p = subprocess.Popen([sys.executable, "-c", "import time; time.sleep(600)"], start_new_session=True)
    try:
        proc = tmp_path / "proc"
        (proc / "4242").mkdir(parents=True)                   # listed, but its stat is gone: the lost member
        monkeypatch.setattr(mt, "CENSUS_TRIES", 5)
        assert mt.group_census(p.pid, str(proc)) == ({}, True)
        assert mt.group_alive(p, str(proc)) is True
        # the handoff: the first census loses the member, the next ones see its live replacement
        seen = iter([({}, True), ({999: "S"}, False)])
        monkeypatch.setattr(mt, "group_census", lambda pgid, proc="/proc": next(seen))
        assert mt.group_alive(p) is True
        # a stable zombie-only group (two lossless censuses alike) is gone
        calls = iter([({}, True), ({7: "Z"}, False), ({7: "Z"}, False)])
        monkeypatch.setattr(mt, "group_census", lambda pgid, proc="/proc": next(calls))
        assert mt.group_alive(p) is False
    finally:
        p.kill()
        p.wait()


# --- m7-harden3: carried row 1 #3 (2026-11-22 21:40, m7-harden2 review P2 #3) ---------------------------------------------------
def fake_proc(root, pgid, unrelated, zombie=7):
    """A /proc with one stable zombie member of PGID and an unrelated real process UNRELATED whose stat cannot be read."""
    (root / str(unrelated)).mkdir(parents=True, exist_ok=True)        # listed, stat unreadable every time
    (root / str(zombie)).mkdir(exist_ok=True)
    (root / str(zombie) / "stat").write_text(f"{zombie} (python) Z 1 {pgid} {pgid} 0 -1\n")
    return root


def test_harden3_row1_3_an_unrelated_unreadable_process_is_no_lost_member(tmp_path):
    """Carried row 1 #3 (m7-harden2 review P2 #3): every stat error counted as a lost member before membership was known, so an
    unrelated process whose stat stayed unreadable kept a zombie-only group live on every retry, and the wait after SIGKILL hung.
    A process whose group the kernel names (os.getpgid) as another one is no member; one that is gone is still a lost candidate."""
    p = subprocess.Popen([sys.executable, "-c", "import time; time.sleep(600)"], start_new_session=True)
    other = subprocess.Popen([sys.executable, "-c", "import time; time.sleep(600)"], start_new_session=True)
    try:
        proc = fake_proc(tmp_path / "proc", p.pid, other.pid)
        assert mt.group_census(p.pid, str(proc)) == ({7: "Z"}, False)
        assert mt.group_alive(p, str(proc)) is False                   # the stable zombie-only group is gone
        (proc / "4242").mkdir()                                       # a vanished candidate (no such pid): still lost
        if not os.path.exists("/proc/4242"):
            assert mt.group_census(p.pid, str(proc)) == ({7: "Z"}, True)
    finally:
        for x in (p, other):
            x.kill()
            x.wait()


IGNORE_SIGINT = "import signal, sys, time; signal.signal(signal.SIGINT, signal.SIG_IGN); open(sys.argv[1], 'w').close(); time.sleep(600)"


def ignore_sigint(monkeypatch, tmp_path):
    """(command, its ready file): the cap begins once it ignores SIGINT."""
    up = tmp_path / "up"
    ready_clock.popen_ready(monkeypatch, mt, lambda env: up.exists())
    return [sys.executable, "-c", IGNORE_SIGINT, str(up)], up


def zombie_after_kill(monkeypatch, after):
    """Drive run_call's cap path: the group probe always finds the group (an unreaped zombie member whose parent is outside it), the
    census shows a live member until SIGKILL is sent and AFTER(pgid) from then on."""
    real_killpg, killed = os.killpg, []

    def killpg(pgid, sig):
        if sig == 0:
            return None
        if sig == mt.signal.SIGKILL:
            killed.append(pgid)
        return real_killpg(pgid, sig)
    monkeypatch.setattr(mt.os, "killpg", killpg)
    monkeypatch.setattr(mt, "group_census", lambda pgid, proc="/proc": after(pgid) if killed else ({pgid: "S"}, False))
    monkeypatch.setattr(mt, "GRACE", 0.2)
    monkeypatch.setattr(mt, "CENSUS_TRIES", 3)


def test_harden3_row1_3_the_post_sigkill_wait_ends_with_an_unrelated_unreadable_process(monkeypatch, tmp_path):
    """Carried row 1 #3: the post-SIGKILL wait with a stable zombie member and a persistent unrelated stat failure hung (no limit).
    Now the census settles, the wait ends, and the call returns its own outcome."""
    other = subprocess.Popen([sys.executable, "-c", "import time; time.sleep(600)"], start_new_session=True)
    real_census = mt.group_census
    try:
        zombie_after_kill(monkeypatch, lambda pgid: real_census(pgid, str(fake_proc(tmp_path / f"proc{pgid}", pgid, other.pid))))
        monkeypatch.setattr(mt, "KILL_WAIT", 120.0, raising=False)   # raising=False: the pre-fix run shows the hang itself
        box = []
        cmd, up = ignore_sigint(monkeypatch, tmp_path)
        th = __import__("threading").Thread(target=lambda: box.append(mt.run_call(cmd, 0.3)), daemon=True)
        th.start()
        ready_clock.wait_ready(up.exists)
        th.join(60)
        assert box, "run_call still waits after SIGKILL"
        rc, _, _, capped, _ = box[0]
        assert capped and rc == -9, box[0]
    finally:
        other.kill()
        other.wait()


def test_harden3_row1_3_the_wait_after_sigkill_is_bounded_and_fails(monkeypatch, tmp_path, capsys):
    """Carried row 1 #3: a census that never settles after SIGKILL made run_call wait forever. The wait is bounded (KILL_WAIT), and
    a group that does not empty is a merge-test FAILURE (never a pass or an inconclusive timeout)."""
    zombie_after_kill(monkeypatch, lambda pgid: ({7: "Z"}, True))      # a candidate lost on every scan: never settles
    monkeypatch.setattr(mt, "KILL_WAIT", 0.5)
    rc, _, err, capped, _ = mt.run_call(ignore_sigint(monkeypatch, tmp_path)[0], 0.3)
    assert capped and rc == mt.UNSETTLED and "did not empty" in err, (rc, err)
    monkeypatch.setattr(mt, "run_call", lambda cmd, t, *_: (mt.UNSETTLED, "", "", True, ""))
    monkeypatch.delenv("MERGETESTS_PYTEST", raising=False)
    monkeypatch.chdir(tmp_path)
    (tmp_path / "tests").mkdir()
    (tmp_path / "tests/test_a.py").write_text("x\n")
    monkeypatch.setattr(mt, "changed_paths", lambda base: ["tests/test_a.py"])
    monkeypatch.setattr(mt, "git", lambda *a: "tests/test_a.py")
    failed = tmp_path / "failed.txt"
    assert mt.main(["--base", "B", "--cap", "300", "--failed", str(failed)]) == 1
    out = capsys.readouterr().out
    assert "mergetests: FAILED unsettled:" in out and "INCONCLUSIVE" not in out and "passed" not in out, out
    assert failed.read_text().startswith("unsettled:")


# --- m7-harden4 row 2 (harden3 review P2 #4) ------------------------------------------------------------------------------------
def test_harden4_row2_an_unreaped_leader_never_gets_an_unbounded_wait(monkeypatch):
    """Harden3 review P2 #4: after SIGKILL and a census that never settles (the leader in uninterruptible sleep, never reaped),
    run_call called a bare `p.wait()` before returning UNSETTLED, a wait with no limit. A mocked leader that stays unreaped past
    every deadline fails the test on any wait without a timeout; the call returns the failure at the deadline."""
    sent = []

    class Leader:
        pid, returncode = 4_000_000, None

        def __init__(self, *a, **k):
            pass

        def wait(self, timeout=None):
            if timeout is None:
                raise AssertionError("unbounded p.wait() on an unreaped leader")
            mt.time.sleep(min(timeout, 0.05))
            raise subprocess.TimeoutExpired("pytest", timeout)

        def poll(self):
            return None

    monkeypatch.setattr(mt.subprocess, "Popen", Leader)
    monkeypatch.setattr(mt.os, "killpg", lambda pgid, sig: sent.append(sig) if sig else None)
    monkeypatch.setattr(mt, "group_census",
                        lambda pgid, proc="/proc": ({7: "D"}, False) if mt.signal.SIGKILL in sent else ({pgid: "S"}, False))
    monkeypatch.setattr(mt, "GRACE", 0.2)
    monkeypatch.setattr(mt, "KILL_WAIT", 0.3)
    rc, _, err, capped, _ = mt.run_call(["pytest"], 0.1)
    assert capped and rc == mt.UNSETTLED and "did not empty" in err, (rc, err)
    assert sent == [mt.signal.SIGINT, mt.signal.SIGKILL], sent


def test_harden4_row2_a_settled_group_whose_leader_is_not_reaped_is_unsettled(monkeypatch):
    """Harden3 review P2 #4: the group census empties but the leader is still not reapable: the leader's wait is bounded too, and
    the call fails at the deadline instead of blocking."""
    class Leader:
        pid, returncode = 4_000_001, None

        def __init__(self, *a, **k):
            pass

        def wait(self, timeout=None):
            if timeout is None:
                raise AssertionError("unbounded p.wait() on an unreaped leader")
            raise subprocess.TimeoutExpired("pytest", timeout)

        def poll(self):
            return None

    monkeypatch.setattr(mt.subprocess, "Popen", Leader)
    monkeypatch.setattr(mt, "group_alive", lambda p, proc="/proc": False)
    monkeypatch.setattr(mt.os, "killpg", lambda pgid, sig: None)
    monkeypatch.setattr(mt, "KILL_WAIT", 0.2)
    rc, _, err, capped, _ = mt.run_call(["pytest"], 0.1)
    assert capped and rc == mt.UNSETTLED and "leader" in err, (rc, err)


# --- m7-harden4 row 5 (orchestrator): pytest -v prints a skip or xfail reason after the outcome word ---------------------------
REASON_LINES = [
    "tests/test_x.py::test_s SKIPPED (needs [asm] at 50% done)                [ 40%]",
    "tests/test_x.py::test_xf XFAIL (bug [x] 100%)                            [ 60%]",
    "tests/test_x.py::test_p[a[b]c] SKIPPED (skip ] [ 5%)                     [ 80%]",
    "tests/test_x.py::test_xp XPASS (fixed (it seems) [ 1%])                  [ 90%]",
    "tests/test_x.py::test_s2 SKIPPED (was PASSED once, then FAILED)",
    "tests/test_x.py::test_plain_skip SKIPPED                                 [100%]",
]


def test_harden4_row5_skip_and_xfail_reasons_with_brackets_and_percent_are_done_lines():
    """Row 5: `SKIPPED (reason)` / `XFAIL (reason)` (pytest -v since 7) were unreadable progress lines, so one skip with a reason
    before the cap failed the merge test. A reason may hold brackets, percent signs, parentheses and outcome words."""
    for line in REASON_LINES:
        m = mt.DONE_LINE.match(line)
        assert m and m.group(1) == line.split()[0], line
    assert mt.progress("\n".join(REASON_LINES) + "\n") == ([], None)
    # the reason never hides or forges a failure: a FAILED line is still one, an id with an outcome word and parentheses inside
    # is read whole, and a reason only follows a skip-type outcome
    out = "\n".join(REASON_LINES[:2] + ["tests/test_x.py::test_f[a SKIPPED (b)] FAILED                    [ 95%]"]) + "\n"
    assert mt.progress(out) == (["tests/test_x.py::test_f[a SKIPPED (b)]"], None)
    assert mt.progress("tests/test_x.py::test_f FAILED (x)        [ 5%]\n")[0] == [
        "unreadable progress line: tests/test_x.py::test_f FAILED (x)        [ 5%]"]
    # a running last line is still recognised after reason lines
    assert mt.progress("\n".join(REASON_LINES) + "\ntests/test_x.py::test_next\n") == ([], "tests/test_x.py::test_next")


def test_harden4_row5_real_pytest_reason_lines_before_the_cap_are_inconclusive(monkeypatch, tmp_path, capsys):
    """Row 5: a real pytest -v run whose skip and xfail reasons hold brackets and percent signs, then a test still running at the
    cap, is INCONCLUSIVE (no failure seen); the reason lines were unreadable before, which made it FAILED."""
    real_pytest_dir(monkeypatch, tmp_path, "import time\nimport pytest\n\n"
                    "@pytest.mark.skip(reason='needs [asm] at 50% done')\ndef test_s():\n    pass\n\n"
                    "@pytest.mark.xfail(reason='bug [x] 100%')\ndef test_xf():\n    assert 0\n\n"
                    "@pytest.mark.parametrize('v', ['a[b]c'])\ndef test_p(v):\n    pytest.skip('skip ] [ 5%')\n\n"
                    "def test_slow():\n    time.sleep(600)\n")
    monkeypatch.setattr(mt, "GRACE", 5.0)
    ready_clock.popen_ready(monkeypatch, mt, ready_clock.started_nodes("tests/test_a.py::test_slow"))
    assert mt.main(["--base", "B", "--cap", "8", "--failed", str(tmp_path / "f")]) == 1
    out = capsys.readouterr().out
    assert "mergetests: INCONCLUSIVE" in out and "running: tests/test_a.py::test_slow" in out, out[-3000:]


def test_progress_reads_a_skip_reason():
    """pytest -v prints `SKIPPED (reason)`, the reason cut to the terminal width; only SKIPPED/XFAIL take one."""
    out = ("tests/test_a.py::test_x SKIPPED (no...) [ 78%]\n"
           "tests/test_a.py::test_w XFAIL (known bug) [ 79%]\n"
           "tests/test_b.py::test_y PASSED [ 80%]\n"
           "tests/test_b.py::test_z\n")
    assert mt.progress(out) == ([], "tests/test_b.py::test_z")
    bad = "tests/test_a.py::test_x PASSED (odd) [ 78%]\ntests/test_b.py::test_z\n"
    assert mt.progress(bad)[0] == ["unreadable progress line: tests/test_a.py::test_x PASSED (odd) [ 78%]"]


# --- m7-parpytest1: the calls run with pytest-xdist workers (-n N --dist loadgroup) under a memory cap -------------------------
def calls_of(monkeypatch, tmp_path, env):
    """The run_call commands and extra env main() makes for one changed test file with ENV set."""
    one_file(monkeypatch, tmp_path)
    for k, v in env.items():
        monkeypatch.setenv(k, v)
    calls = []
    monkeypatch.setattr(mt, "run_call", lambda cmd, t, xenv=None: calls.append((cmd, xenv)) or (0, "", "", False, ""))
    return calls


def test_workers_default_to_eight_with_loadgroup_and_a_memory_cap(monkeypatch, tmp_path, capsys):
    monkeypatch.delenv("MERGETESTS_WORKERS")
    calls = calls_of(monkeypatch, tmp_path, {})
    monkeypatch.setattr(mt, "mem_prefix", lambda limit: (["CAP", str(limit), "--"], {"MERGETESTS_MEMCAP": str(limit)}, "capped"))
    assert mt.main(["--base", "B", "--cap", "60"]) == 0
    (cmd, xenv), = calls
    assert cmd[:3] == ["CAP", str(16 * 2**30), "--"] and xenv == {"MERGETESTS_MEMCAP": str(16 * 2**30)}
    i = cmd.index("-v")
    assert cmd[i - 4:i] == ["-n", "8", "--dist", "loadgroup"] and cmd[-1] == "tests/test_a.py"
    assert "mergetests: 8 xdist workers (-n 8 --dist loadgroup), capped" in capsys.readouterr().out


def test_workers_zero_is_todays_serial_call(monkeypatch, tmp_path, capsys):
    calls = calls_of(monkeypatch, tmp_path, {"MERGETESTS_WORKERS": "0", "MERGETESTS_MEMMAX": "4G"})
    monkeypatch.setattr(mt, "mem_prefix", lambda limit: pytest.fail("no cap when serial"))
    assert mt.main(["--base", "B", "--cap", "60"]) == 0
    (cmd, xenv), = calls
    assert cmd == [*mt.pytest_cmd(60)[:-1], cmd[len(mt.pytest_cmd(60)) - 1], "-v", "-p", "no:cacheprovider", "-p", "mergetests_hook",
                   "-rfE", "tests/test_a.py"] and "-n" not in cmd and not xenv
    assert cmd[0] == sys.executable and "systemd-run" not in cmd and "prlimit" not in cmd
    assert "mergetests: serial (no -n)" in capsys.readouterr().out


def test_workers_and_memmax_overrides(monkeypatch, tmp_path, capsys):
    calls = calls_of(monkeypatch, tmp_path, {"MERGETESTS_WORKERS": "3", "MERGETESTS_MEMMAX": "none"})
    assert mt.main(["--base", "B", "--cap", "60"]) == 0
    (cmd, xenv), = calls
    assert cmd[0] == sys.executable and cmd[cmd.index("-n") + 1] == "3" and not xenv
    assert "3 xdist workers (-n 3 --dist loadgroup), no memory cap" in capsys.readouterr().out
    for k, v in (("MERGETESTS_WORKERS", "-1"), ("MERGETESTS_WORKERS", "eight"), ("MERGETESTS_MEMMAX", "lots")):
        monkeypatch.setenv("MERGETESTS_WORKERS", "2")
        monkeypatch.setenv("MERGETESTS_MEMMAX", "1G")
        monkeypatch.setenv(k, v)
        assert mt.main(["--base", "B", "--cap", "60"]) == 2, (k, v)
    assert [mt.mem_bytes(x) for x in ("16G", "8192m", "1024", "0", "none", "1.5G")] == [16 * 2**30, 8 * 2**30, 1024, 0, 0, None]


def fake_cap_tools(monkeypatch, present, probe, cgroup_max=None):
    """mem_prefix's world: PRESENT the tools shutil.which finds; PROBE {tool: exit code, or an exception to raise} for `tool ... true`;
    CGROUP_MAX the memory.max of the cgroup we run in (None: `max`, no limit; m7-mjsgap1: a test run inside an MJS job has one)."""
    monkeypatch.setattr(mt.shutil, "which", lambda name: f"/usr/bin/{name}" if name in present else None)
    monkeypatch.setattr(mt, "cgroup_memmax", lambda *a, **k: cgroup_max, raising=False)
    tried = []

    def run(cmd, **kw):
        tried.append(cmd[0])
        assert cmd[-1] == "true" and kw.get("timeout") == 30, cmd
        r = probe[cmd[0]]
        if isinstance(r, BaseException):
            raise r
        return subprocess.CompletedProcess(cmd, r, b"", b"")
    monkeypatch.setattr(mt.subprocess, "run", run)
    return tried


@pytest.mark.parametrize("present, probe, why", [
    ((), {}, "systemd-run --user --scope: systemd-run not found; cgroup memory.max: none set; prlimit --as: prlimit not found"),
    (("systemd-run",), {"systemd-run": 1}, "systemd-run --user --scope: probe exit 1; cgroup memory.max: none set; prlimit --as: prlimit not found"),
    (("prlimit",), {"prlimit": 1}, "systemd-run --user --scope: systemd-run not found; cgroup memory.max: none set; prlimit --as: probe exit 1"),
    (("systemd-run", "prlimit"), {"systemd-run": OSError("no bus"), "prlimit": subprocess.TimeoutExpired("prlimit", 30)},
     "systemd-run --user --scope: OSError; cgroup memory.max: none set; prlimit --as: TimeoutExpired"),
    (("systemd-run", "prlimit"), {"systemd-run": 1, "prlimit": 126}, "systemd-run --user --scope: probe exit 1; cgroup memory.max: none set; prlimit --as: probe exit 126"),
])
def test_review_p2_2_no_working_cap_mechanism_gives_no_prefix(monkeypatch, present, probe, why):
    """m7-parpytest1 review P2 #2: a nonzero cap that neither systemd-run nor prlimit can set gives prefix None (main stops)."""
    tried = fake_cap_tools(monkeypatch, present, probe)
    assert mt.mem_prefix(2**30) == (None, {}, why)
    assert tried == [t for t in ("systemd-run", "prlimit") if t in present]


def test_review_p2_2_each_working_mechanism_and_the_explicit_zero(monkeypatch):
    fake_cap_tools(monkeypatch, ("systemd-run", "prlimit"), {"systemd-run": 0, "prlimit": 0})
    prefix, xenv, note = mt.mem_prefix(2**30)
    assert prefix[:3] == ["systemd-run", "--user", "--scope"] and prefix[-1] == "--" and xenv == {"MERGETESTS_MEMCAP": str(2**30)}
    assert "systemd user scope" in note
    fake_cap_tools(monkeypatch, ("systemd-run", "prlimit"), {"systemd-run": 1, "prlimit": 0})     # the fallback
    assert mt.mem_prefix(2**30) == (["prlimit", f"--as={2**30}", "--"], {}, "memory cap 1024 MiB per process (prlimit --as; no systemd user scope)")
    tried = fake_cap_tools(monkeypatch, (), {})
    assert mt.mem_prefix(0) == ([], {}, "no memory cap (MERGETESTS_MEMMAX=0)") and tried == []     # explicit 0: no probe at all



# --- m7-mjsgap1: inside an MJS job (no systemd user scope, a cgroup v2 memory.max per job) ------------------------------------------
def test_mjsgap1_no_scope_but_a_cgroup_limit_gives_no_prlimit(monkeypatch):
    """MJS jobs 261202-053409-3d8825 (pubaudit1): with no user scope mergetests fell back to prlimit --as, under which ASan cannot map
    its shadow memory (tests/test_entryalias.py's sanitizer test failed). A cgroup limit is relied on instead: no prefix at all."""
    tried = fake_cap_tools(monkeypatch, ("systemd-run", "prlimit"), {"systemd-run": 1, "prlimit": 0}, cgroup_max=12 * 2**30)
    prefix, xenv, note = mt.mem_prefix(16 * 2**30)
    assert prefix == [] and "prlimit" not in tried, (prefix, tried)
    assert xenv == {"MERGETESTS_MEMCAP": str(12 * 2**30)}       # the hook reports the peak against that cgroup's limit
    assert note == ("memory cap 12288 MiB (this cgroup's memory.max, e.g. the MJS job's -m; no systemd user scope; asked 16384 MiB)")
    tried = fake_cap_tools(monkeypatch, ("systemd-run", "prlimit"), {"systemd-run": 0, "prlimit": 0}, cgroup_max=12 * 2**30)
    assert mt.mem_prefix(2**30)[0][:3] == ["systemd-run", "--user", "--scope"]      # a working scope still comes first
    fake_cap_tools(monkeypatch, ("prlimit",), {"prlimit": 0}, cgroup_max=None)      # no cgroup limit: prlimit as before
    assert mt.mem_prefix(2**30)[0] == ["prlimit", f"--as={2**30}", "--"]


@pytest.mark.parametrize("cgroup, files, want", [
    ("0::/mjs.slice/job\n", {"mjs.slice/job/memory.max": "12884901888\n"}, 12884901888),
    ("0::/\n", {"memory.max": "4294967296\n"}, 4294967296),                   # a container's own namespace root
    ("0::/user.slice\n", {"user.slice/memory.max": "max\n"}, None),           # no limit
    ("0::/gone\n", {}, None),                                                   # unreadable
    ("1:memory:/x\n", {"x/memory.max": "1024\n"}, None),                       # cgroup v1 only: not v2
    ("0::/z\n", {"z/memory.max": "0\n"}, None),
])
def test_mjsgap1_cgroup_memmax_reads_this_process_cgroup(tmp_path, cgroup, files, want):
    (tmp_path / "cgroup").write_text(cgroup)
    root = tmp_path / "fs"
    for rel, text in files.items():
        (root / rel).parent.mkdir(parents=True, exist_ok=True)
        (root / rel).write_text(text)
    assert mt.cgroup_memmax(str(tmp_path / "cgroup"), str(root)) == want

def test_review_p2_2_main_stops_before_pytest_when_no_cap_can_be_set(monkeypatch, tmp_path, capsys):
    calls = calls_of(monkeypatch, tmp_path, {"MERGETESTS_WORKERS": "8", "MERGETESTS_MEMMAX": "16G"})
    fake_cap_tools(monkeypatch, (), {})
    assert mt.main(["--base", "B", "--cap", "60", "--failed", str(tmp_path / "f")]) == 2
    assert calls == []                                              # pytest never started
    out = capsys.readouterr().out
    assert ("mergetests: SETUP FAILED: no memory cap of 16384 MiB could be set (systemd-run --user --scope: systemd-run not found; "
            "cgroup memory.max: none set; prlimit --as: prlimit not found); pytest not started") in out, out
    assert (tmp_path / "f").read_text() == "setup: no memory cap could be set\n"
    for off in ("0", "none"):                                       # only an explicit 0 or none runs uncapped
        monkeypatch.setenv("MERGETESTS_MEMMAX", off)
        assert mt.main(["--base", "B", "--cap", "60"]) == 0
        cmd, xenv = calls.pop()
        assert cmd[0] == sys.executable and not xenv and "-n" in cmd
        assert "8 xdist workers (-n 8 --dist loadgroup), no memory cap (MERGETESTS_MEMMAX=0)" in capsys.readouterr().out


def test_the_plan_budgets_wall_time_with_workers():
    sel = {"tests/test_a.py": "changed", "tests/test_b.py": "names x", "tests/test_c.py": "names y"}
    times = {"tests/test_a.py": 400.0, "tests/test_b.py": 300.0, "tests/test_c.py": 500.0}
    assert mt.plan(sel, times, 600) == (list(sel), [])
    assert mt.plan(sel, times, 600, 8) == (["tests/test_a.py", "tests/test_b.py", "tests/test_c.py"], [])   # 1200 / 5 = 240 s
    assert mt.speedup(0) == 1.0 and mt.speedup(8) == mt.PAR_SPEEDUP and mt.speedup(1) == 1.0
    assert mt.plan(sel, times, 100, 8) == (list(sel), [])


def test_xdist_progress_names_every_running_test_and_reads_completions():
    out = ("8 workers [5 items]\nscheduling tests via LoadGroupScheduling\n\n"
           "tests/test_s.py::test_a \ntests/test_s.py::test_b[MML Coder] \ntests/test_s.py::test_c[1]@grp \n"
           "[gw0] [ 20%] PASSED tests/test_s.py::test_a \n[gw2] [ 40%] SKIPPED tests/test_s.py::test_c[1]@grp \n"
           "tests/test_s.py::test_d \n")
    assert mt.xdist_progress(out) == ([], "tests/test_s.py::test_b[MML Coder], tests/test_s.py::test_d")
    bad, running = mt.xdist_progress(out + "[gw1] [ 60%] FAILED tests/test_s.py::test_d \n")
    assert bad == ["tests/test_s.py::test_d"] and running == "tests/test_s.py::test_b[MML Coder]"
    bad, _ = mt.xdist_progress(out + "[gw1] [ 60%] UNKNOWN tests/test_s.py::test_d\n[gw1] [ 70%]\n")
    assert bad == ["unreadable progress line: [gw1] [ 60%] UNKNOWN tests/test_s.py::test_d",
                   "unreadable progress line: [gw1] [ 70%]"]
    # run 1 of the acceptance: start lines whose parameter ids do not balance are starts, not unreadable lines
    odd = ('tests/test_f.py::test_n[["VSync"-["VSync_old"-x.py:6: `VSync`] \ntests/test_n.py::test_y[rules: [\\n-invalid YAML] \n'
           '[gw3] [ 50%] PASSED tests/test_f.py::test_n[["VSync"-["VSync_old"-x.py:6: `VSync`] \n')
    assert mt.xdist_progress(odd) == ([], "tests/test_n.py::test_y[rules: [\\n-invalid YAML]")
    # the serial reader would take the open starts as unreadable lines: the xdist reader is used with workers only
    assert mt.progress("tests/test_s.py::test_a \ntests/test_s.py::test_b \n")[0] != []


def test_hook_events_keep_every_open_start():
    ev = "".join(json.dumps(e) + "\n" for e in (["start", "t::a"], ["start", "t::b"], ["finish", "t::a"], ["start", "t::c"],
                                                 ["failed", "t::c"], ["peak", [100, 200]]))
    assert mt.hook_events(ev) == (["t::c"], "t::b, t::c")
    assert mt.hook_peak(ev + '["peak", [1,') == [100, 200] and mt.hook_peak(ev.replace('[100, 200]', '"x"')) is None


def test_the_hook_reads_its_scopes_peak_only_for_the_cap_it_was_given(tmp_path):
    sys.path.insert(0, str(ROOT / "tools/orch/pytest_hook"))
    import mergetests_hook as hook
    cg = tmp_path / "cg/user.slice/run-1.scope"
    cg.mkdir(parents=True)
    (cg / "memory.max").write_text("1024\n")
    (cg / "memory.peak").write_text("512\n")
    (tmp_path / "self").write_text("0::/user.slice/run-1.scope\n")
    assert hook.cgroup_peak("1024", tmp_path / "self", str(tmp_path / "cg")) == [512, 1024]
    assert hook.cgroup_peak("2048", tmp_path / "self", str(tmp_path / "cg")) is None
    assert hook.cgroup_peak("1024", tmp_path / "missing", str(tmp_path / "cg")) is None


HANG_FIXTURE = """import os, time
from pathlib import Path
import pytest

LEFT = Path(os.environ["PARPY_LEFT"])


@pytest.fixture
def scratch(request):
    d = LEFT / request.node.name
    d.mkdir(parents=True)
    (LEFT.parent / f"pid-{os.getpid()}").write_text(request.node.name)      # the worker running this test
    yield d
    import shutil
    shutil.rmtree(d)


@pytest.mark.parametrize("i", range(2))
def test_quick(i):
    pass


@pytest.mark.parametrize("who", ["MML Coder", "two"], ids=["MML Coder", "two"])
def test_hang(scratch, who):
    time.sleep(600)
"""


def test_real_xdist_cap_names_the_hanging_tests_kills_the_workers_and_tears_down(monkeypatch, tmp_path, capsys):
    """Supervision control (m7-parpytest1): two workers each stuck in a fixture test at the cap: INCONCLUSIVE names both, the
    SIGINT runs the fixture teardown (no scratch dir left), every worker is gone when main returns."""
    real_pytest_dir(monkeypatch, tmp_path, HANG_FIXTURE)
    monkeypatch.setenv("MERGETESTS_WORKERS", "2")
    monkeypatch.setenv("PARPY_LEFT", str(tmp_path / "left"))
    monkeypatch.setattr(mt, "GRACE", ready_clock.GUARD)      # a guard only: the wait ends when the group has torn down and gone
    both = ready_clock.started_nodes("tests/test_a.py::test_hang[MML Coder]", "tests/test_a.py::test_hang[two]")
    ready_clock.popen_ready(monkeypatch, mt, lambda env: both(env) and len(list(tmp_path.glob("pid-*"))) == 2)
    rc = mt.main(["--base", "B", "--cap", "10", "--failed", str(tmp_path / "f")])     # counted from both tests hanging
    out = capsys.readouterr().out
    assert rc == 1, out[-8000:]
    line = next(l for l in out.splitlines() if l.startswith("mergetests: INCONCLUSIVE"))
    assert "tests/test_a.py::test_hang[MML Coder]" in line and "tests/test_a.py::test_hang[two]" in line, out[-3000:]
    assert "mergetests: 2 xdist workers (-n 2 --dist loadgroup)" in out
    left = tmp_path / "left"
    assert not left.exists() or list(left.iterdir()) == [], list(left.iterdir())
    pids = [int(p.name[4:]) for p in tmp_path.glob("pid-*")]
    assert len(pids) == 2 and all(dead(p) for p in pids), pids        # both workers, gone when main returned
    assert (tmp_path / "f").read_text().startswith("cut off running")


def test_real_xdist_failure_is_named_and_the_worker_writes_no_event(monkeypatch, tmp_path, capsys):
    real_pytest_dir(monkeypatch, tmp_path, "import pytest\n\n\n@pytest.mark.parametrize('i', range(4))\ndef test_x(i):\n"
                    "    assert i != 2\n")
    monkeypatch.setenv("MERGETESTS_WORKERS", "2")
    seen = {}
    real = mt.run_call

    def keep(cmd, t, xenv=None):
        r = real(cmd, t, xenv)
        seen["events"] = r[4]
        return r
    monkeypatch.setattr(mt, "run_call", keep)
    assert mt.main(["--base", "B", "--cap", "60", "--failed", str(tmp_path / "f")]) == 1
    assert (tmp_path / "f").read_text() == "tests/test_a.py::test_x[2]\n"
    starts = [json.loads(l)[1] for l in seen["events"].splitlines() if json.loads(l)[0] == "start"]
    assert sorted(starts) == [f"tests/test_a.py::test_x[{i}]" for i in range(4)]       # once each: the controller's alone
    out = capsys.readouterr().out
    if "(systemd user scope, MemoryMax)" in out:      # the scope's peak; the prlimit fallback says "no systemd user scope" (m7-mjsenv1)
        assert re.search(r"mergetests: peak memory \d+ MiB of the 16384 MiB cap", out), out[-2000:]
    elif "(this cgroup's memory.max" in out:          # an MJS job's container limit (m7-mjsgap1): the peak against that limit
        cap = re.search(r"memory cap (\d+) MiB \(this cgroup's memory.max", out).group(1)
        assert re.search(rf"mergetests: peak memory \d+ MiB of the {cap} MiB cap", out) or "peak memory" not in out, out[-2000:]


# --- m7-parpytest1fix: the shared-path scan (tools/orch/xdist_pathscan.py) ---------------------------------------------------------
PATHSCAN_FIXTURE = '''import pytest
from pathlib import Path
ROOT = Path(__file__).resolve().parents[1]
WORK = ROOT / "build/pc/scan-work"


@pytest.mark.parametrize("i", range(3))
def test_shared_case(i):
    (ROOT / "build" / "pc" / "scan-case.txt").write_text(str(i))


@pytest.mark.parametrize("i", range(3))
def test_per_case(i, tmp_path):
    (tmp_path / "build" / "x.txt").write_text(str(i))


def test_a():
    WORK.mkdir(parents=True, exist_ok=True)


def test_b():
    (WORK / "b").write_text("b")


@pytest.mark.xdist_group("g")
@pytest.mark.parametrize("i", range(3))
def test_grouped(i):
    (ROOT / "build/pc/grouped.txt").write_text(str(i))


def test_reads_only():
    assert (ROOT / "build/pc/read-only.txt").exists() or True
'''


def test_the_shared_path_scan_lists_cases_and_shared_names_and_skips_grouped_and_tmp_path(tmp_path):
    sys.path.insert(0, str(ROOT / "tools/orch"))
    import xdist_pathscan as scan
    f = tmp_path / "test_fake.py"
    f.write_text(PATHSCAN_FIXTURE)
    out, texts, grouped = scan.scan(f)
    got = {(text, tuple(users)) for _, text, users, _ in out}
    assert got == {("build/pc/scan-case.txt", ("test_shared_case",)), ("build/pc/scan-work", ("test_a", "test_b"))}, out
    assert grouped == ["test_grouped"]
    r = subprocess.run([sys.executable, str(ROOT / "tools/orch/xdist_pathscan.py"), str(f)], capture_output=True, text=True)
    assert r.returncode == 0 and r.stdout.splitlines()[-1] == \
        "xdist_pathscan: 2 candidate(s) in 1 file(s), 0 path(s) across files (1 test files scanned)", r.stdout


# --- m7-mergecap1: pytest's temporary files off a network temp root -----------------------------------------------------------------
def net_root(monkeypatch, tmp_path, local_type="ext2/ext3", min_kb="1"):
    """MML_TMPDIR on a (pretended) NFS root and one candidate folder of LOCAL_TYPE (stat -f types faked by MERGETESTS_FSTYPES)."""
    root, local = tmp_path / "root", tmp_path / "local"
    root.mkdir()
    local.mkdir()
    monkeypatch.setenv("MML_TMPDIR", str(root))
    monkeypatch.setenv("MERGETESTS_FSTYPES", f"{root}=nfs {local}={local_type}")
    monkeypatch.setenv("MERGETESTS_LOCAL_MIN_KB", min_kb)
    monkeypatch.delenv("MERGETESTS_LOCAL_TMP", raising=False)
    return root, local


def test_a_local_temp_root_is_left_alone(monkeypatch, tmp_path):
    root, local = net_root(monkeypatch, tmp_path)
    monkeypatch.setenv("MERGETESTS_FSTYPES", f"{root}=ext2/ext3 {local}=ext2/ext3")
    assert mt.local_tmp([str(local)]) == (None, "")
    assert list(local.iterdir()) == []


def test_a_network_temp_root_moves_pytest_temp_to_the_local_candidate(monkeypatch, tmp_path):
    """MJS 261215-070125-9bb488: ~150 ms per git call on the farm's NFS /tmp, ~3 ms on its local /var/tmp."""
    root, local = net_root(monkeypatch, tmp_path)
    d, note = mt.local_tmp([str(tmp_path / "missing"), str(local)])
    assert d is not None and Path(d).parent == local and Path(d).is_dir()
    assert note.startswith(f"mergetests: temp root {root} is nfs; pytest temp (MML_TMPDIR, so TMPDIR and --basetemp) in local {d} ")


@pytest.mark.parametrize("kind, min_kb, why", [("tmpfs", "1", ": tmpfs)"), ("nfs4", "1", ": nfs4)"), ("fuse.sshfs", "1", ": fuse.sshfs)"),
                                               ("ext2/ext3", str(2**60), " GiB free, under 1099511627776 GiB)")])
def test_no_fitting_candidate_keeps_the_temp_root_and_says_why(monkeypatch, tmp_path, kind, min_kb, why):
    root, local = net_root(monkeypatch, tmp_path, kind, min_kb)
    d, note = mt.local_tmp([str(local)])
    assert d is None and list(local.iterdir()) == []
    assert note.startswith(f"mergetests: temp root {root} is nfs and no local folder fits ({local}: ") and note.endswith("(slow)")
    assert why in note


def test_the_temp_root_probe_walks_up_to_an_existing_folder(monkeypatch, tmp_path):
    root, local = net_root(monkeypatch, tmp_path)
    monkeypatch.setenv("MML_TMPDIR", str(root / "not/yet"))
    d, note = mt.local_tmp([str(local)])
    assert d is not None and f"temp root {root} is nfs" in note


def test_local_tmp_switches(monkeypatch, tmp_path):
    root, local = net_root(monkeypatch, tmp_path)
    monkeypatch.setenv("MERGETESTS_LOCAL_TMP", "0")
    assert mt.local_tmp([str(local)]) == (None, "") and list(local.iterdir()) == []
    monkeypatch.setenv("MERGETESTS_FSTYPES", f"{root}=ext2/ext3 {local}=ext2/ext3")
    monkeypatch.setenv("MERGETESTS_LOCAL_TMP", str(local))       # an explicit folder is used even on a local root
    d, _ = mt.local_tmp()
    assert d is not None and Path(d).parent == local


def test_main_hands_the_local_folder_to_pytest_and_removes_it(monkeypatch, tmp_path, capsys):
    root, local = net_root(monkeypatch, tmp_path)
    one_file(monkeypatch, tmp_path)
    monkeypatch.setattr(mt, "LOCAL_CANDIDATES", (str(local),))
    seen = tmp_path / "seen"
    fp = tmp_path / "fakepytest"
    fp.write_text(f"import os, pathlib\nd = os.environ['MML_TMPDIR']\npathlib.Path(d, 'x').write_text('x')\n"
                  f"pathlib.Path({str(seen)!r}).write_text(d)\n")
    monkeypatch.setenv("MERGETESTS_PYTEST", f"{sys.executable} {fp}")
    assert mt.main(["--base", "B", "--cap", "30"]) == 0
    out = capsys.readouterr().out
    used = Path(seen.read_text())
    assert used.parent == local and f"in local {used} " in out and "mergetests: 1 test files passed" in out
    assert not used.exists() and list(local.iterdir()) == []       # removed when the run ends

LONG = "".join(f"3000\ttests/test_{n}.py\n" for n in ("value", "second"))


def parts_setup(r, fake, times=LONG):
    """Stored times decide between the build job and parts; the build tools log each call with the job that made it."""
    (r / ".team/orch").mkdir(parents=True, exist_ok=True)
    (r / ".team/orch/pytest-times.tsv").write_text(times)
    calls = fake.parent / "calls"
    for tool in ("ninja", "make"):
        path = fake / tool
        path.write_text(path.read_text().replace("\n", f'\necho "$MJS_JOB_ID {tool} $*" >> {calls}\n', 1))
    return calls


def jobs_and_calls(calls):
    jobs = {}
    for line in calls.read_text().splitlines():
        job, _, call = line.partition(" ")
        jobs.setdefault(job, []).append(call)
    return list(jobs.values())


# m7-wingate20a: parts_setup edits include/value.h (a Windows build input), so mergetip runs make pc-win-compile in the build job.
FULL_BUILD = ["ninja -j8", "ninja -j8 expected", "make check", "make pc-check", "make pc", "make pc-win-compile"]
PART_BUILD = ["ninja -j8", "ninja -j8 expected", "ninja -j8 disc gprobe", "make pc"]
REAL_PYTEST = dict(MERGETESTS_WORKERS="8", MERGETESTS_PYTEST=f"{sys.executable} -m pytest")


def test_a_short_selection_runs_in_the_build_job(repo):
    r, fake, tmp = repo
    calls = parts_setup(r, fake, "5\ttests/test_value.py\n7\ttests/test_gone.py\n")
    # Feed a known duration per phase through the real journal and dispatch.
    (r / "tests/conftest.py").write_text("def pytest_runtest_logreport(report):\n    report.duration = 0.25\n")
    git(r, "add", "tests/conftest.py")
    git(r, "commit", "-qm", "fixed phase durations")
    tip = lane(r, "include/value.h", "#define VALUE 1 /* changed */\n")
    result = mergetip(r, fake, tmp, tip, **REAL_PYTEST)
    log = (r / ".team/orch/mergetip.log").read_text()
    assert result.returncode == 0, log
    assert jobs_and_calls(calls) == [FULL_BUILD]
    assert "selected=1 passed=1" in log and "part 0 MJS" not in log and "mt-row " not in log
    times = mt.load_times(r / ".team/orch/pytest-times.tsv")
    assert times == {"tests/test_value.py": 0.75, "tests/test_gone.py": 7}


@pytest.mark.parametrize("long", [False, True])
@pytest.mark.parametrize("step", ["check", "pc-check", "pc"])
def test_a_red_build_starts_no_test_and_no_part(repo, step, long):
    r, fake, tmp = repo
    calls = parts_setup(r, fake, LONG if long else "")
    make = fake / "make"
    make.write_text(make.read_text() + f'[ "$1" != {step} ]\n')
    before = git(r, "rev-parse", "HEAD")
    tip = lane(r, "include/value.h", "#define VALUE 1 /* changed */\n")
    result = mergetip(r, fake, tmp, tip, **REAL_PYTEST)
    log = (r / ".team/orch/mergetip.log").read_text()
    assert result.returncode == 1 and f"CHECK FAILED (make {step})" in log, log
    assert len(jobs_and_calls(calls)) == 1 and "mergetests: selected" not in log
    assert git(r, "rev-parse", "HEAD") == before


@pytest.mark.parametrize("sigint,ending", [("default", "incomplete: not run=1"), ("ignore", "selected=2 passed=2")])
def test_a_selection_cut_off_in_the_build_job_runs_whole_in_a_part(repo, sigint, ending):
    """The stored time was wrong: the build job stops at its cap, and only the part's complete run lets the merge through. The running
    test dies of the SIGINT, or it goes on and ends within the grace, so that every result is there."""
    r, fake, tmp = repo
    calls = parts_setup(r, fake, "1\ttests/test_value.py\n")
    parts = r / "tools/orch/merge_parts.py"
    source, changes = re.subn(r"^INLINE_CAP = .*", "INLINE_CAP = 73.5", parts.read_text(), flags=re.M)
    assert changes == 1
    parts.write_text(source)
    # The two workers can start in either order. Hold the slow one until
    # SIGINT, and expire the real Popen wait only once the controller has
    # recorded the quick result. The part has its own normal wait.
    script = r / "tools/orch/mergetests.py"
    text = script.read_text()
    # Charge exactly a quarter second to the inline selection. Keep the
    # arithmetic, the part's clock and all teardown clocks intact.
    for prefix, stamp in (("deadline = ", 100.0), ("left = deadline - ", 100.25)):
        read = prefix + "time.monotonic()"
        assert text.count(read) == 1
        text = text.replace(read, prefix + f"(time.monotonic() if STREAM else {stamp})")
    text, changes = re.subn(r"^GRACE = .*", f"GRACE = {ready_clock.GUARD}", text, flags=re.M)
    assert changes == 1
    received = tmp / "inline-timeout"
    wait = "                p.wait(timeout=timeout)"
    interrupt = "                    os.killpg(p.pid, signal.SIGINT)"
    assert text.count(wait) == text.count(interrupt) == 1
    ready, release, armed = tmp / "running", tmp / "interrupted", tmp / "armed"
    script.write_text(text.replace(wait, f"""
                if not STREAM:
                    with Path({str(received)!r}).open("a") as record:
                        print(timeout, file=record)
                    guard_end = time.monotonic() + {ready_clock.GUARD}
                    def both_ready():
                        rows = JOURNAL.read_text().split("\\n")[:-1]
                        return Path({str(ready)!r}).exists() and any(
                            json.loads(row)[:3] == ["done", "tests/test_value.py::test_quick", "passed"] for row in rows)
                    while not both_ready() and p.poll() is None and time.monotonic() < guard_end:
                        time.sleep(0.02)
                    if both_ready():
                        Path({str(armed)!r}).touch()
                    timeout = 0
                p.wait(timeout=timeout)""").replace(
        interrupt, interrupt + f"\n                    Path({str(release)!r}).touch()"))
    (r / "tests/test_value.py").write_text(f"""# include/value.h
import os, time
from pathlib import Path

def test_quick():
    pass

def test_slow():
    if not os.environ["MT_STREAM"]:
        Path({str(ready)!r}).touch()
        end = time.monotonic() + 300
        while {sigint == "default"} or not Path({str(release)!r}).exists():
            assert time.monotonic() < end, "missing interrupt"
            time.sleep(0.02)
""")
    git(r, "commit", "-qam", "slow test")
    tip = lane(r, "include/value.h", "#define VALUE 1 /* changed */\n")
    command = f"env --{sigint}-signal=INT {REAL_PYTEST['MERGETESTS_PYTEST']}"
    result = mergetip(r, fake, tmp, tip, MERGETESTS_CAP="180", **{**REAL_PYTEST, "MERGETESTS_PYTEST": command})
    log = (r / ".team/orch/mergetip.log").read_text()
    assert received.read_text().splitlines() == ["73.25"], log
    assert result.returncode == 0, log
    inline, cut, part = log.partition("build job: cut off with no failure")
    assert armed.exists() and release.exists(), log
    assert cut and ending in inline and "part 0 MJS" in part and "selected=2 passed=2" in part, log
    assert jobs_and_calls(calls) == [FULL_BUILD, PART_BUILD]


@pytest.mark.parametrize("fault", ["result", "journal", "log"])
def test_a_pass_of_the_build_job_without_its_results_is_refused(repo, fault):
    """Planted fault: the worker says PASS, but its journal lost a result or is gone."""
    r, fake, tmp = repo
    parts_setup(r, fake, "")
    script = r / "tools/orch/merge_parts.py"
    damage = ("journal.write_text(journal.read_text().splitlines()[0] + '\\n')" if fault == "result" else "journal.unlink()")
    text = script.read_text()
    old = '        print("mt-complete", len(done))\n'
    assert text.count(old) == 1
    if fault == "log":             # the journal is whole, but the log lost the line that names the selected file
        script = r / "tools/orch/mergetests.py"
        text, old = script.read_text(), '        print(f"mergetests: selected {f} '
        assert text.count(old) == 1
        script.write_text(text.replace(old, old.replace("selected", "picked")))
    else:
        script.write_text(text.replace(old, old + "        " + damage + "\n"))
    git(r, "commit", "-qam", "damaged worker")
    before = git(r, "rev-parse", "HEAD")
    tip = lane(r, "include/value.h", "#define VALUE 1 /* changed */\n")
    result = mergetip(r, fake, tmp, tip, **REAL_PYTEST)
    log = (r / ".team/orch/mergetip.log").read_text()
    assert " PASS\n" in log and result.returncode == 1 and "CHECK FAILED (MJS: " in log, log
    assert git(r, "rev-parse", "HEAD") == before


def test_a_failing_test_in_a_part_stops_the_merge(repo):
    r, fake, tmp = repo
    parts_setup(r, fake)
    before = git(r, "rev-parse", "HEAD")
    result = mergetip(r, fake, tmp, lane(r, "include/value.h", "#define VALUE 2\n"), **REAL_PYTEST)
    log = (r / ".team/orch/mergetip.log").read_text()
    assert result.returncode == 1 and "part 0 MJS" in log and "FAILED vs BASE" in log, log
    assert git(r, "rev-parse", "HEAD") == before


@pytest.mark.parametrize("cut", [False, True])
def test_mergetip_waits_for_both_parts(repo, cut):
    r, fake, tmp = repo
    calls = parts_setup(r, fake)
    (r / "tests/test_second.py").write_text(
        "# include/value.h\ndef test_second():\n    assert True\n")
    git(r, "add", "tests")
    git(r, "commit", "-qm", "second selection")
    before = git(r, "rev-parse", "HEAD")
    tip = lane(r, "include/value.h", "#define VALUE 1 /* changed */\n")
    result = mergetip(r, fake, tmp, tip, MERGETESTS_WORKERS="8",
                      MERGETESTS_PYTEST=f"{sys.executable} -m pytest", MERGETESTS_CAP="0.001" if cut else "180")
    log = (r / ".team/orch/mergetip.log").read_text()
    assert "part 0 MJS" in log and "part 1 MJS" in log, log
    assert jobs_and_calls(calls)[0] == FULL_BUILD and set(map(tuple, jobs_and_calls(calls)[1:])) == {tuple(PART_BUILD)}
    assert "build job: 2 files, expected wall 1200 s" in log
    assert "mt-row " not in log
    if cut:
        assert "key mml-mergetests-" in log.split("CHECK FAILED (")[-1], log
    assert result.returncode == int(cut), log
    if cut:
        assert git(r, "rev-parse", "HEAD") == before and "not run=" in log
    else:
        assert "selected=2 passed=2" in log
        times = mt.load_times(r / ".team/orch/pytest-times.tsv")
        assert set(times) == {"tests/test_value.py", "tests/test_second.py"}


def test_moved_during_part_rebuilds_and_discards_success(repo):
    r, fake, tmp = repo
    calls = parts_setup(r, fake)
    tip = lane(r, "include/value.h", "#define VALUE 1 /* changed */\n")
    result = mergetip(r, fake, tmp, tip, FAKE_MOVE_DURING_PART="1")
    log = (r / ".team/orch/mergetip.log").read_text()
    assert result.returncode == 0 and "moved during MJS" in log, log
    # The part measured the test, so the second candidate runs it in its build job. It builds and tests anew all the same.
    first, second = log.split("moved during MJS")
    assert "part 0 MJS" in first and "part 0 MJS" not in second, log
    assert "selected=1 passed=1" in first and "selected=1 passed=1" in second, log
    assert jobs_and_calls(calls) == [FULL_BUILD, PART_BUILD, FULL_BUILD]
    assert git(r, "log", "-1", "--format=%s", "HEAD^1").strip() == "hand merge"
