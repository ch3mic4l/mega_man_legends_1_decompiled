"""mergetests --base-compare (m7-mergebase1, retro 2026-12-14 #2, user ruling): the merge gate and `make mergetests-range` pass a tip
that adds no failure over BASE, run in the same job on the same host. A tmp git repo with synthetic test files; no game data."""
import json
import os
import subprocess
import sys
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools/orch"))
import mergetests as mt  # noqa: E402
import ready_clock  # noqa: E402

PASS = "def test_ok():\n    assert True\n"
FAIL = "def test_bad():\n    assert False\n"


def git(repo, *args):
    subprocess.run(["git", *args], cwd=repo, check=True, capture_output=True, stdin=subprocess.DEVNULL)


def commit(repo, files, msg):
    for name, text in files.items():
        p = repo / name
        if text is None:
            p.unlink()
            continue
        p.parent.mkdir(parents=True, exist_ok=True)
        p.write_text(text)
    git(repo, "add", "-A")
    git(repo, "commit", "-qm", msg)


@pytest.fixture
def repo(tmp_path, monkeypatch):
    r = tmp_path / "lane"
    r.mkdir()
    for args in (["init", "-q", "-b", "lane"], ["config", "user.name", "t"], ["config", "user.email", "t@example.invalid"]):
        git(r, *args)
    (r / ".gitignore").write_text(".venv/\nbuild/\n")
    (r / "build").mkdir()
    (r / "build/marker").write_text("built\n")
    monkeypatch.chdir(r)
    monkeypatch.setenv("MERGETESTS_WORKERS", "0")
    monkeypatch.setenv("MERGETESTS_PYTEST", f"{sys.executable} -m pytest")
    monkeypatch.setenv("TMPDIR", str(tmp_path))
    monkeypatch.delenv("MJS_JOB_ID", raising=False)
    return r


def run(capsys, *args):
    rc = mt.main(["--base", "base", "--times", "/nonexistent", "--cap", "120", *args])
    return rc, capsys.readouterr().out


def two_commits(repo, base_files, tip_files):
    commit(repo, base_files, "base")
    git(repo, "tag", "base")
    commit(repo, tip_files, "tip")


def test_a_failure_the_tip_adds_fails(repo, capsys, tmp_path):
    two_commits(repo, {"tests/test_a.py": PASS}, {"tests/test_a.py": PASS + FAIL})
    rc, out = run(capsys, "--base-compare", "--failed", str(tmp_path / "f"))
    assert rc == 1, out
    last = out.rstrip().splitlines()[-1]
    assert last.startswith("mergetests: FAILED vs BASE ") and "1 new: tests/test_a.py::test_bad" in last, last
    assert "0 shared; 0 BASE-only" in last
    assert (tmp_path / "f").read_text() == "tests/test_a.py::test_bad\n"


def test_the_same_failure_on_both_sides_passes_and_names_it(repo, capsys):
    two_commits(repo, {"tests/test_a.py": PASS + FAIL}, {"tests/test_a.py": "# tip\n" + PASS + FAIL})
    rc, out = run(capsys, "--base-compare")
    assert rc == 0, out
    last = out.rstrip().splitlines()[-1]
    assert last.startswith("mergetests: 1 test files passed vs BASE "), last
    assert "0 new; 1 shared: tests/test_a.py::test_bad; 0 BASE-only" in last
    assert "mergetests: KNOWN " in out and " MJS none BASE " in out and out.count("mergetests: KNOWN") == 1
    # the BASE worktree is gone afterwards
    listed = subprocess.run(["git", "worktree", "list"], capture_output=True, text=True, check=True).stdout
    assert len(listed.strip().splitlines()) == 1, listed


def test_strict_mode_still_fails_on_a_shared_failure(repo, capsys):
    two_commits(repo, {"tests/test_a.py": PASS + FAIL}, {"tests/test_a.py": "# tip\n" + PASS + FAIL})
    rc, out = run(capsys)
    assert rc == 1 and out.rstrip().splitlines()[-1] == "mergetests: FAILED tests/test_a.py::test_bad", out


def test_a_base_only_failure_passes_and_is_counted(repo, capsys):
    fixed = "def test_fixed():\n    assert False\n"
    two_commits(repo, {"tests/test_a.py": PASS + FAIL + fixed},
                {"tests/test_a.py": PASS + FAIL + fixed.replace("False", "True")})
    rc, out = run(capsys, "--base-compare")
    assert rc == 0, out
    last = out.rstrip().splitlines()[-1]
    assert "0 new; 1 shared: tests/test_a.py::test_bad; 1 BASE-only: tests/test_a.py::test_fixed" in last, last


def test_a_clean_tip_passes_without_a_base_run(repo, capsys, monkeypatch):
    monkeypatch.setattr(mt, "run_base", lambda *a: pytest.fail("BASE must not run for a clean tip"))
    two_commits(repo, {"tests/test_a.py": FAIL}, {"tests/test_a.py": PASS})
    rc, out = run(capsys, "--base-compare")
    assert rc == 0 and out.rstrip().splitlines()[-1] == "mergetests: 1 test files passed", out


def test_a_collection_error_on_the_tip_only_fails(repo, capsys):
    two_commits(repo, {"tests/test_a.py": PASS}, {"tests/test_a.py": "import no_such_module_xyz\n" + PASS})
    rc, out = run(capsys, "--base-compare")
    assert rc == 1, out
    assert "FAILED collection: tests/test_a.py" in out.rstrip().splitlines()[-1], out


def test_a_collection_error_on_both_sides_blocks(repo, capsys):
    two_commits(repo, {"tests/test_a.py": "import no_such_module_xyz\n"}, {"tests/test_a.py": "import no_such_module_xyz\n# tip\n"})
    rc, out = run(capsys, "--base-compare")
    assert rc == 1 and "FAILED collection: tests/test_a.py" in out.rstrip().splitlines()[-1], out


def test_a_test_file_new_at_the_tip_has_no_base_failures(repo, capsys):
    two_commits(repo, {"tests/test_a.py": PASS}, {"tests/test_b.py": FAIL})
    rc, out = run(capsys, "--base-compare")
    assert rc == 1 and "0 of the 1 selected files exist there" in out, out


def test_a_base_run_that_cannot_start_gives_no_verdict(repo, capsys, tmp_path, monkeypatch):
    def broken(*a):
        raise RuntimeError("git worktree add base failed: disk full")
    monkeypatch.setattr(mt, "base_tree", broken)
    two_commits(repo, {"tests/test_a.py": PASS + FAIL}, {"tests/test_a.py": "# tip\n" + PASS + FAIL})
    rc, out = run(capsys, "--base-compare", "--failed", str(tmp_path / "f"))
    assert rc == mt.NO_VERDICT == 3, out
    last = out.rstrip().splitlines()[-1]
    assert last.startswith("mergetests: NO VERDICT (MJS GAP: the BASE run could not start: git worktree add base failed"), last
    assert "PASS" not in last and "passed" not in last
    assert (tmp_path / "f").read_text().startswith("no verdict:")


def test_a_real_setup_failure_gives_no_verdict(repo, capsys, monkeypatch):
    """The BASE worktree's folder cannot be made (a full disk): no verdict, never a pass. (A read-only TMPDIR is no such case:
    tempfile falls back to /tmp, so the farm run of r1 passed that setup and the test failed; the error is raised here instead.)"""
    two_commits(repo, {"tests/test_a.py": PASS + FAIL}, {"tests/test_a.py": "# tip\n" + PASS + FAIL})
    real = mt.tempfile.mkdtemp

    def mkdtemp(*a, **k):  # TemporaryDirectory passes the prefix by position
        if k.get("prefix", a[1] if len(a) > 1 else None) == "mergetests-base-":
            raise OSError(28, "No space left on device")
        return real(*a, **k)
    monkeypatch.setattr(mt.tempfile, "mkdtemp", mkdtemp)
    rc, out = run(capsys, "--base-compare")
    assert rc == 3 and "NO VERDICT (MJS GAP: the BASE run could not start: no temporary folder" in out, out


def test_a_missing_base_worktree_gives_no_verdict(repo, capsys, monkeypatch):
    """git worktree add fails for BASE: no verdict, never a pass."""
    two_commits(repo, {"tests/test_a.py": PASS + FAIL}, {"tests/test_a.py": "# tip\n" + PASS + FAIL})
    monkeypatch.setattr(mt, "base_tree", lambda *a: (_ for _ in ()).throw(RuntimeError("git worktree add failed")))
    rc, out = run(capsys, "--base-compare")
    assert rc == 3 and "could not start: git worktree add failed" in out, out


def test_an_incomplete_base_run_gives_no_verdict_for_a_new_failure(repo, capsys, monkeypatch):
    monkeypatch.setattr(mt, "run_base", lambda *a: {"ids": ["timeout: the 120 s cap was used up before tests/test_a.py started"],
                                                     "inconclusive": False, "capped": True})
    two_commits(repo, {"tests/test_a.py": PASS}, {"tests/test_a.py": PASS + FAIL})
    rc, out = run(capsys, "--base-compare")
    assert rc == 3 and "NO VERDICT vs BASE" in out and "the BASE run is incomplete" in out, out


def test_a_tip_capped_after_an_inherited_failure_fails_whatever_base_shows(repo, capsys, tmp_path, monkeypatch):
    """mergebase1 review P2 #1: an inherited failing test, then a TIP-only hang cut off by the cap. BASE fails the same test and
    completes; the capped TIP is still a failure (the strict timeout-after-a-failure rule), never 'no new failure over BASE'."""
    hang = "import time\n\ndef test_zhang():\n    time.sleep(600)\n"
    two_commits(repo, {"tests/test_a.py": PASS + FAIL}, {"tests/test_a.py": "# tip\n" + PASS + FAIL + "\n" + hang})
    ready_clock.popen_ready(monkeypatch, mt, ready_clock.started_nodes("tests/test_a.py::test_zhang"))
    rc, out = run(capsys, "--base-compare", "--cap", "20", "--failed", str(tmp_path / "f"))
    assert rc == 1, out
    last = out.rstrip().splitlines()[-1]
    assert last.startswith("mergetests: FAILED (the TIP run hit the cap after a failure") and "tests/test_a.py::test_bad" in last, last
    assert (tmp_path / "f").read_text() == "tests/test_a.py::test_bad\n"
    assert "running the same selection at BASE" not in out, out


@pytest.mark.parametrize("inconclusive", [False, True], ids=["cut-off-after-a-failure", "later-call-timed-out-without-one"])
def test_a_capped_tip_fails_even_when_base_shares_every_failure(repo, capsys, monkeypatch, inconclusive):
    """Both capped shapes run_selection returns with a failing node (the call that failed was cut off; or an earlier call failed and a
    later one timed out with no failure of its own): nonzero whatever BASE shows."""
    monkeypatch.setattr(mt, "run_selection", lambda *a, **k: {"ids": ["tests/test_a.py::test_bad"], "inconclusive": inconclusive,
                                                              "capped": True})
    monkeypatch.setattr(mt, "run_base", lambda *a: {"ids": ["tests/test_a.py::test_bad"], "inconclusive": False, "capped": False})
    two_commits(repo, {"tests/test_a.py": PASS + FAIL}, {"tests/test_a.py": "# tip\n" + PASS + FAIL})
    rc, out = run(capsys, "--base-compare")
    assert rc == 1 and "FAILED (the TIP run hit the cap after a failure" in out, out


def test_an_uncapped_tip_with_only_ids_is_unproved(repo, capsys, monkeypatch):
    monkeypatch.setattr(mt, "run_selection", lambda *a, **k: {"ids": ["tests/test_a.py::test_bad"], "inconclusive": False,
                                                              "capped": False})
    monkeypatch.setattr(mt, "run_base", lambda *a: {"ids": ["tests/test_a.py::test_bad"], "inconclusive": False, "capped": False})
    two_commits(repo, {"tests/test_a.py": PASS + FAIL}, {"tests/test_a.py": "# tip\n" + PASS + FAIL})
    rc, out = run(capsys, "--base-compare")
    assert rc == 1 and "UNPROVED" in out and "mergetests: KNOWN" not in out, out


def test_a_tip_note_is_not_comparable_and_fails(repo, capsys, monkeypatch):
    monkeypatch.setattr(mt, "run_selection", lambda *a, **k: {"ids": ["pytest exit 3"], "inconclusive": False, "capped": False})
    monkeypatch.setattr(mt, "run_base", lambda *a: pytest.fail("a note is never compared"))
    two_commits(repo, {"tests/test_a.py": PASS}, {"tests/test_a.py": "# tip\n" + PASS})
    rc, out = run(capsys, "--base-compare")
    assert rc == 1 and "not comparable with BASE" in out, out


def test_the_base_tree_isolates_the_builds_and_is_removed(repo, tmp_path):
    commit(repo, {"tests/test_a.py": PASS}, "base")
    links = mt.base_tree("HEAD", str(repo), tmp_path / "bt")
    try:
        assert not os.path.lexists(tmp_path / "bt/build")
    finally:
        mt.drop_tree(str(repo), tmp_path / "bt", links)
    assert not (tmp_path / "bt").exists() and (repo / "build/marker").read_text() == "built\n"


def test_a_listed_test_failing_on_the_tip_only_still_fails(repo, capsys):
    known = repo / "known.md"
    known.write_text("| date | MJS job | BASE | test |\n| --- | --- | --- | --- |\n"
                     "| 2026-12-14 | j1 | abc | `tests/test_a.py::test_bad` |\n")
    two_commits(repo, {"tests/test_a.py": PASS}, {"tests/test_a.py": PASS + FAIL})
    rc, out = run(capsys, "--base-compare", "--known", str(known))
    assert rc == 1 and "1 new: tests/test_a.py::test_bad" in out, out


def test_a_listed_shared_failure_is_marked(repo, capsys):
    known = repo / "known.md"
    known.write_text("| 2026-12-14 | j1 | abc | `tests/test_a.py::test_bad` |\n")
    two_commits(repo, {"tests/test_a.py": PASS + FAIL}, {"tests/test_a.py": "# tip\n" + PASS + FAIL})
    rc, out = run(capsys, "--base-compare", "--known", str(known))
    assert rc == 0 and "tests/test_a.py::test_bad (listed)" in out, out


@pytest.fixture(params=["", "| 2026-12-13 | 261213-120000-aaaaaa | abcdef012345 | `tests/test_c.py::t` |\n"],
                ids=["empty", "prior-job"])
def known_start(request):
    # Keep the real preamble and table, independent of the merge service's history.
    lines = (ROOT / "docs/mergetests-known-failures.md").read_text().splitlines()
    end = lines.index("| --- | --- | --- | --- |")
    assert lines[end - 1] == "| date | MJS job | BASE | test (pytest node id) |"
    return "\n".join(lines[:end + 1]) + "\n" + request.param


def test_record_known_appends_once_per_job_and_id(tmp_path, capsys, known_start):
    known = tmp_path / "known.md"
    known.write_text(known_start)
    log = tmp_path / "log"
    log.write_text("noise\n"
                   "mergetests: KNOWN 2026-12-14 MJS 261214-120000-abcdef BASE 0123456789ab tests/test_a.py::test_x[a b]\n"
                   "mergetests: KNOWN 2026-12-14 MJS 261214-120000-abcdef BASE 0123456789ab tests/test_a.py::test_x[a b]\n"
                   "mergetests: KNOWN 2026-12-14 MJS 261214-120000-abcdef BASE 0123456789ab tests/test_b.py (listed)\n"
                   "mergetests: KNOWN 2026-12-14 MJS 261214-120000-abcdef BASE 0123456789ab tests/test_b.py\n"
                   "mergetests: KNOWN 2026-12-14 MJS 261214-999999-ffffff BASE 0123456789ab tests/test_c.py::t\n")
    args = ["--base", "x", "--record-known", str(log), "--known", str(known), "--job", "261214-120000-abcdef"]
    expected = (known_start
                + "| 2026-12-14 | 261214-120000-abcdef | 0123456789ab | `tests/test_a.py::test_x[a b]` |\n"
                + "| 2026-12-14 | 261214-120000-abcdef | 0123456789ab | `tests/test_b.py` |\n")
    assert mt.main(args) == 0 and "2 known failure row(s)" in capsys.readouterr().out
    assert known.read_text() == expected
    assert mt.main(args) == 0 and "0 known failure row(s)" in capsys.readouterr().out
    assert known.read_text() == expected
    both = args + ["--job", "261214-999999-ffffff"]
    assert mt.main(both) == 0 and "1 known failure row(s)" in capsys.readouterr().out
    assert known.read_text() == expected + "| 2026-12-14 | 261214-999999-ffffff | 0123456789ab | `tests/test_c.py::t` |\n"
    assert sorted(mt.known_ids(known)) == ["tests/test_a.py::test_x[a b]", "tests/test_b.py", "tests/test_c.py::t"]


def test_record_known_needs_no_base(tmp_path, capsys):
    """mergebase1 review P2 #2: --base belongs to the test run only; --record-known is accepted without it."""
    known, log = tmp_path / "known.md", tmp_path / "log"
    known.write_text("| date | MJS job | BASE | test |\n| --- | --- | --- | --- |\n")
    log.write_text("mergetests: KNOWN 2026-12-14 MJS j1 BASE 0123456789ab tests/test_a.py::t\n")
    assert mt.main(["--record-known", str(log), "--job", "j1", "--known", str(known)]) == 0
    assert "1 known failure row(s)" in capsys.readouterr().out


def test_a_test_run_without_base_is_refused(capsys):
    assert mt.main(["--times", "/nonexistent"]) == 2 and "--base REV is needed" in capsys.readouterr().out


def hook_record_known():
    """mergetip.sh's own record_known block (from the KNOWN= line to the function's closing brace), as the hook defines it."""
    lines = (ROOT / "tools/orch/mergetip.sh").read_text().splitlines()
    start = next(i for i, ln in enumerate(lines) if ln.startswith("KNOWN="))
    end = next(i for i in range(start, len(lines)) if lines[i] == "}")
    return "\n".join(lines[start:end + 1]) + "\n"


def test_the_merge_hook_records_and_commits_the_shared_failures(tmp_path, known_start):
    """The hook's exact --record-known command line, run as the hook runs it after a merge (in the integration checkout): it appends
    the job's KNOWN rows to the tracked list and commits that file alone."""
    r = tmp_path / "integ"
    (r / "docs").mkdir(parents=True)
    (r / "tools/orch").mkdir(parents=True)
    (r / ".venv/bin").mkdir(parents=True)
    for args in (["init", "-q", "-b", "mml1-1.0"], ["config", "user.name", "t"], ["config", "user.email", "t@example.invalid"]):
        git(r, *args)
    (r / ".venv/bin/python").write_text(f'#!/bin/sh\nexec "{sys.executable}" "$@"\n')
    (r / ".venv/bin/python").chmod(0o755)
    (r / ".gitignore").write_text(".venv/\nmerge.log\n")
    (r / "tools/orch/mergetests.py").write_text((ROOT / "tools/orch/mergetests.py").read_text())
    (r / "docs/mergetests-known-failures.md").write_text(known_start)
    git(r, "add", "-A")
    git(r, "commit", "-qm", "merge")
    log = r / "merge.log"
    log.write_text("mergetests: KNOWN 2026-12-14 MJS 261214-120000-abcdef BASE 0123456789ab tests/test_a.py::test_x\n"
                   "mergetests: KNOWN 2026-12-14 MJS 261214-999999-ffffff BASE 0123456789ab tests/test_c.py::t\n")
    env = {**os.environ, "L": str(log), "job": "261214-120000-abcdef", "LANE": "lane6", "SHA": "0123456789ab", "TR": ""}
    p = subprocess.run(["bash", "-c", hook_record_known() + 'record_known "$job" 261214-111111-aaaaaa'], cwd=r, env=env, text=True, capture_output=True,
                       stdin=subprocess.DEVNULL, timeout=60)
    assert p.returncode == 0, p.stderr
    text = log.read_text()
    assert "not updated" not in text and "mergetip.sh: mergetests: 1 known failure row(s) appended" in text, text
    known = (r / "docs/mergetests-known-failures.md").read_text()
    assert known == known_start + "| 2026-12-14 | 261214-120000-abcdef | 0123456789ab | `tests/test_a.py::test_x` |\n"
    head = subprocess.run(["git", "log", "-1", "--format=%s", "--name-only"], cwd=r, text=True, capture_output=True, check=True).stdout
    assert head.split("\n")[0] == "[docs] mergetests known failures: MJS 261214-120000-abcdef (lane6 0123456789ab)", head
    assert head.split()[-1] == "docs/mergetests-known-failures.md", head
    assert subprocess.run(["git", "status", "--porcelain"], cwd=r, text=True, capture_output=True, check=True).stdout == ""


def test_the_recipe_compares_with_base_unless_strict():
    env = {k: v for k, v in os.environ.items() if k not in ("MAKEFLAGS", "MFLAGS", "MAKELEVEL", "BASE", "MT_ARGS", "MT_STRICT")}
    def dry(*extra):
        return subprocess.run(["make", "-n", "--no-print-directory", "mergetests-range", "BASE=HEAD", *extra], cwd=ROOT, env=env,
                              text=True, capture_output=True, stdin=subprocess.DEVNULL, timeout=60).stdout
    assert "--base-compare --known docs/mergetests-known-failures.md" in dry()
    assert "--base-compare" not in dry("MT_STRICT=1")


def test_the_merge_gate_runs_the_base_compare_and_records_the_list():
    checks = (ROOT / "tools/orch/mjs_checks.sh").read_text()
    assert 'mergetests.py --base "$base" --base-compare --known docs/mergetests-known-failures.md' in checks
    tip = (ROOT / "tools/orch/mergetip.sh").read_text()
    assert "--record-known" in tip and tip.count('record_known "${result[@]}"') == 1


def test_the_base_run_gets_the_local_temp_folder_too(repo, capsys, monkeypatch, tmp_path):
    """m7-mergecap1land1: the local-temp move (m7-mergecap1) covers the --base-compare BASE run as well as the TIP selection: both
    see the same local MML_TMPDIR, each in its own tree, and the folder is gone when the run ends."""
    root, local, log = tmp_path / "nfsroot", tmp_path / "local", tmp_path / "seen.log"
    root.mkdir()
    local.mkdir()
    monkeypatch.setenv("MML_TMPDIR", str(root))
    monkeypatch.setenv("MERGETESTS_FSTYPES", f"{root}=nfs {local}=ext2/ext3")
    monkeypatch.setenv("MERGETESTS_LOCAL_MIN_KB", "1")
    monkeypatch.delenv("MERGETESTS_LOCAL_TMP", raising=False)
    monkeypatch.setattr(mt, "LOCAL_CANDIDATES", (str(local),))
    seen = ("import os\n\ndef test_seen():\n"
            f"    with open({str(log)!r}, 'a') as f:\n"
            "        f.write(os.getcwd() + ' ' + os.environ.get('MML_TMPDIR', '-') + '\\n')\n"
            "    assert False\n")
    two_commits(repo, {"tests/test_a.py": seen}, {"tests/test_a.py": "# tip\n" + seen})
    rc, out = run(capsys, "--base-compare")
    assert rc == 0, out
    assert "0 new; 1 shared: tests/test_a.py::test_seen" in out.rstrip().splitlines()[-1], out
    lines = [ln.split(" ") for ln in log.read_text().splitlines()]
    assert len(lines) == 2, lines                           # the TIP run, then the BASE run
    (tip_cwd, tip_tmp), (base_cwd, base_tmp) = lines
    assert Path(tip_cwd).resolve() == repo.resolve() and Path(base_cwd).resolve() != repo.resolve()
    assert tip_tmp == base_tmp and Path(tip_tmp).parent == local, lines
    assert f"in local {tip_tmp} " in out
    assert list(local.iterdir()) == []                      # removed when the run ends


# --- m7-sigintflake1 (brief item 3): a FAILED verdict carries each failure's pytest section, `mergetests| ` lines, above it ----------
LOUD = "def test_bad():\n    x = 'the cause'\n    assert x == 'fine'\n"


def tb_lines(out):
    return [line for line in out.splitlines() if line.startswith(mt.TB_PREFIX)]


def test_a_new_failure_s_traceback_is_printed_above_the_verdict(repo, capsys):
    two_commits(repo, {"tests/test_a.py": PASS}, {"tests/test_a.py": PASS + LOUD})
    rc, out = run(capsys, "--base-compare")
    lines, tb = out.rstrip().splitlines(), tb_lines(out)
    assert rc == 1 and lines[-1].startswith("mergetests: FAILED vs BASE "), out
    assert tb[0] == f"{mt.TB_PREFIX}traceback of tests/test_a.py::test_bad:" and tb[1].startswith(f"{mt.TB_PREFIX}___")
    assert any("assert x == 'fine'" in t for t in tb) and any(t.startswith(f"{mt.TB_PREFIX}E ") for t in tb), tb
    assert lines.index(tb[-1]) < lines.index(next(line for line in lines if "running the same selection" in line))


def test_a_shared_failure_keeps_its_traceback(repo, capsys):
    two_commits(repo, {"tests/test_a.py": PASS + LOUD}, {"tests/test_a.py": "# tip\n" + PASS + LOUD})
    rc, out = run(capsys, "--base-compare")
    assert rc == 0 and any("assert x ==" in line for line in tb_lines(out)), out


def test_the_strict_verdict_prints_the_traceback_too(repo, capsys):
    two_commits(repo, {"tests/test_a.py": PASS}, {"tests/test_a.py": PASS + LOUD})
    rc, out = run(capsys)
    assert rc == 1 and out.rstrip().splitlines()[-1] == "mergetests: FAILED tests/test_a.py::test_bad", out
    assert any("assert x == 'fine'" in t for t in tb_lines(out))


# m7-sigintflake1fix2: each section carries its pytest `path:line:` location line, which ties it to tests/a.py; a section naming no
# file is AMBIGUOUS (tests/test_orch_mergetests.py) and never assigned.
SAMPLE = """=================================== FAILURES ===================================
___________________________ TestA.test_y[p q] ___________________________
    def test_y(self):
>       assert 0
E       assert 0
tests/a.py:5: AssertionError
----------------------------- Captured stdout call -----------------------------
noise
_____________________________ ERROR at setup of test_z _____________________________
    @pytest.fixture
E       RuntimeError: boom
tests/a.py:9: RuntimeError
_____________________________ test_w _____________________________
E   assert 1 == 2
tests/a.py:12: AssertionError
=========================== short test summary info ============================
FAILED tests/a.py::TestA::test_y[p q] - assert 0
"""


def test_failure_sections_find_each_node_by_its_pytest_title():
    got = mt.failure_sections(SAMPLE, ["tests/a.py::TestA::test_y[p q]", "tests/a.py::test_z", "tests/a.py::test_w",
                                       "tests/a.py::test_gone", "tests/a.py"])
    assert set(got) == {"tests/a.py::TestA::test_y[p q]", "tests/a.py::test_z", "tests/a.py::test_w"}
    assert got["tests/a.py::TestA::test_y[p q]"].endswith("tests/a.py:5: AssertionError") and "noise" not in got["tests/a.py::TestA::test_y[p q]"]
    assert got["tests/a.py::test_z"].endswith("tests/a.py:9: RuntimeError") and got["tests/a.py::test_w"].endswith("tests/a.py:12: AssertionError")


def test_a_missing_section_is_said_and_long_ones_keep_their_end(capsys, monkeypatch):
    monkeypatch.setattr(mt, "TB_LINES", 2)
    mt.print_tracebacks(SAMPLE, ["tests/a.py::test_gone", "timeout: a note", "tests/a.py::TestA::test_y[p q]"])
    out = capsys.readouterr().out.splitlines()
    assert out[0] == f"{mt.TB_PREFIX}traceback of tests/a.py::test_gone: not found in the TIP output (not printed by pytest, or cut)"
    assert out[1] == f"{mt.TB_PREFIX}traceback of tests/a.py::TestA::test_y[p q] (its first 3 lines left out):"
    assert out[2:] == [f"{mt.TB_PREFIX}E       assert 0", f"{mt.TB_PREFIX}tests/a.py:5: AssertionError"] and len(out) == 4
    mt.print_tracebacks(None, ["tests/a.py::test_w"])                     # no output kept (a run that never started): said, no crash
    assert "not found in the TIP output" in capsys.readouterr().out




@pytest.mark.parametrize("other", ["ValueError('different')", "TypeError('same')"])
def test_proof_different_errors(repo, capsys, other):
    code = "def test_bad():\n    raise "
    two_commits(repo, {"tests/test_a.py": code + "ValueError('same')"}, {"tests/test_a.py": code + other})
    rc, out = run(capsys, "--base-compare")
    assert rc == 1 and "UNPROVED" in out and "mergetests: KNOWN" not in out, out


def test_proof_paths(repo, capsys):
    code = "from pathlib import Path\ndef test_bad():\n    raise ValueError(Path.cwd() / 'data')\n"
    two_commits(repo, {"tests/test_a.py": code}, {"tests/test_a.py": "# tip\n" + code})
    rc, out = run(capsys, "--base-compare")
    assert rc == 0 and "1 shared" in out and "mergetests: KNOWN" in out, out
    assert "ValueError:" in "\n".join(tb_lines(out)), out


def test_proof_phase(repo, capsys):
    code = "def test_bad():\n    raise ValueError('same')\n"
    setup = code.replace("test_bad", "setup_function") + "def test_bad(): pass\n"
    two_commits(repo, {"tests/test_a.py": code}, {"tests/test_a.py": setup})
    rc, out = run(capsys, "--base-compare")
    assert rc == 1 and "UNPROVED" in out and "mergetests: KNOWN" not in out, out


def test_proof_link(repo, capsys):
    code = "from pathlib import Path\ndef test_link(): assert not Path('build').is_symlink()\n" + FAIL
    two_commits(repo, {"tests/test_a.py": code}, {"tests/test_a.py": "# tip\n" + code})
    rc, out = run(capsys, "--base-compare")
    assert rc == 0 and "0 BASE-only" in out and "linked build" in out, out


def test_proof_hundred(capsys):
    nodes = [f"tests/test_a.py::test_{i}" for i in range(100)]
    mt.print_tracebacks("", nodes, {n: "context\n" * 300 + f"E   ValueError: number-{i}!" for i, n in enumerate(nodes)})
    log = capsys.readouterr().out
    print("100 long failures", len(log.encode()), "bytes")
    assert log.count("traceback of ") == 100 and log.count("left out") == 100
    for i in range(100):
        assert f"ValueError: number-{i}!" in log


def test_proof_clean(monkeypatch, capsys):
    from types import SimpleNamespace
    monkeypatch.setattr(mt, "run_call", lambda *a, **kw: (0, "clean\n", "", False, ""))
    monkeypatch.setattr(mt, "run_base", lambda *a: pytest.fail("BASE on clean tip"))
    assert mt.run_and_judge(SimpleNamespace(cap=30, base_compare=True), ["tests/test_a.py"], [], {}, [], 0) == 0
    assert capsys.readouterr().out == "clean\nmergetests: 1 test files passed\n"


@pytest.mark.parametrize("goal", ["private", "all", "pc", "missing", "symlink"])
def test_proof_build(repo, capsys, goal):
    (repo / "build/pc").mkdir()
    (repo / "build/pc/pc_game").write_text("broken")
    code = ("from pathlib import Path\ndef test_binary():\n"
            "    assert Path('build/pc/pc_game').read_text() == 'working'\n")
    make = ("all:\n\t" + {"all": "false", "symlink": "ln -s . build"}.get(goal, "mkdir -p build/pc")
            + "\npc:\n\t" + {"pc": "false", "missing": "true"}.get(goal, "cp input build/pc/pc_game") + "\n")
    two_commits(repo, {"tests/test_a.py": code, "Makefile": make, "input": "working"},
                {"tests/test_a.py": "# tip\n" + code, "input": "broken"})
    rc, out = run(capsys, "--base-compare")
    if goal == "private":
        assert rc == 1 and "1 new" in out and "0 shared" in out, out
    else:
        assert rc == 3 and "UNPROVED" in out and "BASE make" in out, out
    assert (repo / "build/pc/pc_game").read_text() == "broken"


def test_proof_closed_records():
    node = "tests/test_a.py::test_bad"
    triple = [["failed", node], ["proof", [node, "call", "ValueError", "bad"]], ["traceback", [node, "call", "body"]]]

    def read(rows, suffix=""):
        return mt.failure_proofs("".join(json.dumps(row) + "\n" for row in rows) + suffix)

    assert read(triple) == {node: [("call", "ValueError", "bad")]}
    assert not read(triple, '{"torn"')
    for rows in ([], triple[:1], triple[:2], triple[::-1], triple * 2, triple + [["unknown", node]], triple + [{}]):
        assert not read(rows)
    for index, value in enumerate(("tests/test_b.py", "bogus", "", None)):
        corrupt = json.loads(json.dumps(triple))
        corrupt[1][1][index] = value
        assert not read(corrupt)
    for when in ("setup", "teardown", "collect"):
        assert read(triple[:-1] + [["traceback", [node, when, "body"]]]) == {}


def test_worker_collection_proofs():
    node = "tests/test_a.py"

    def error(message):
        return "".join(json.dumps(row) + "\n" for row in [
            ["failed", node], ["proof", [node, "collect", "builtins.ValueError", message]],
            ["traceback", [node, "collect", "body"]]])

    one = error("bad")
    assert mt.failure_proofs(one * 2, 2) == {node: [("collect", "builtins.ValueError", "bad")]}
    assert not mt.failure_proofs(one * 2)
    assert not mt.failure_proofs(one * 3, 2)
    assert not mt.failure_proofs(one + error("different"), 2)
    assert not mt.failure_proofs(one + error(""), 2)


def test_proof_teardown(repo, capsys):
    code = FAIL + "\ndef teardown_function(): raise RuntimeError('later')\n"
    two_commits(repo, {"tests/test_a.py": FAIL}, {"tests/test_a.py": code})
    rc, out = run(capsys, "--base-compare")
    assert rc == 1 and "UNPROVED" in out and "RuntimeError: later" in "\n".join(tb_lines(out)), out


def test_proof_both_long_phases(capsys):
    node = "tests/test_a.py::test_bad"
    events = "\n".join(json.dumps(["traceback", [node, phase, phase + " begins\n" + "line\n" * 400 + phase + " error"]])
                       for phase in ("call", "teardown"))
    mt.print_tracebacks("", [node], mt.hook_tracebacks(events))
    text = capsys.readouterr().out
    assert text.count("lines left out") == 2
    for phase in ("call", "teardown"):
        assert phase + " begins" in text and phase + " error" in text


@pytest.mark.parametrize("child", ["clone", "checkout", "timeout"])
def test_proof_child_failure(repo, capsys, monkeypatch, child):
    (repo / "build/pc").mkdir()
    (repo / "tools/imgui").mkdir(parents=True)
    (repo / "tools/imgui/x").touch()
    two_commits(repo, {"tests/test_a.py": FAIL}, {"tests/test_a.py": "# tip\n" + FAIL})
    real = subprocess.run

    def fault(cmd, **kwargs):
        if cmd[:2] == ["git", "ls-tree"]:
            return subprocess.CompletedProcess(cmd, 0, "160000 commit " + "a" * 40 + "\ttools/imgui\0")
        if cmd[:2] == ["git", "clone"] and child == "timeout":
            raise subprocess.TimeoutExpired(cmd, 600)
        if cmd[:2] == ["git", child]:
            raise subprocess.CalledProcessError(9, cmd)
        if cmd[:2] == ["git", "clone"]:
            return subprocess.CompletedProcess(cmd, 0)
        return real(cmd, **kwargs)

    monkeypatch.setattr(subprocess, "run", fault)
    rc, out = run(capsys, "--base-compare")
    assert rc == 3 and "MJS GAP" in out and "UNPROVED" in out and "git" in out, out


def launcher(repo, monkeypatch, workers):
    monkeypatch.delenv("MERGETESTS_PYTEST")
    monkeypatch.setenv("MERGETESTS_WORKERS", str(workers))
    monkeypatch.setenv("MERGETESTS_MEMMAX", "0")
    monkeypatch.setenv("MML_TMPDIR", str(repo.parent / "scratch"))
    (repo / ".venv").symlink_to(sys.prefix)


@pytest.mark.parametrize("workers", [0, 2])
@pytest.mark.parametrize("regress", [False, True])
def test_launcher_proof(repo, capsys, monkeypatch, workers, regress):
    """Exercise the real launcher and both checkouts, with a separate passing control."""
    launcher(repo, monkeypatch, workers)
    base = r"""
import os
import pytest
from pathlib import Path

@pytest.fixture(autouse=True, scope="session")
def prior(tmp_path_factory):
    (tmp_path_factory.getbasetemp() / "test_file7").mkdir()

def test_file(tmp_path): (tmp_path / "missing").read_text()
def test_root(): raise ValueError(f"no repo at {Path.cwd()}")
def test_tail(): raise ValueError(f"same cause\nchild pid {os.getpid()}")
def test_long(): raise ValueError("\n \nfirst\n" + "a" * 21000)
def test_prefix(): raise ValueError("a" * 21000 + "end")
def test_kind(): raise ValueError("unchanged")
def test_named(): raise RuntimeError("unchanged")
def test_outside(): raise ValueError(f"{Path.cwd()}-sibling")
@pytest.mark.xfail(strict=True, reason="issue A")
def test_unexpected(): pass
def test_regression(): pass
"""
    # Outside roots must differ only in the negative trial.
    positive = base.replace('f"{Path.cwd()}-sibling"', '"/outside"')
    negative = (base.replace('"missing"', '"other"').replace("same cause", "other cause")
                .replace("first", "second").replace('"end"', '"changed"')
                .replace('ValueError("unchanged")', 'TypeError("unchanged")')
                .replace("test_named", "test_new").replace("issue A", "issue B")
                .replace("test_regression(): pass", "test_regression(): assert False"))
    control = PASS
    two_commits(repo, {"tools/mml_temp.py": (ROOT / "tools/mml_temp.py").read_text(),
                       "tests/test_a.py": control, "tests/test_b.py": base if regress else positive},
                {"tests/test_a.py": control + "# tip\n",
                 "tests/test_b.py": (negative if regress else positive).replace("test_file7", "test_file9")})
    rc, out = run(capsys, "--base-compare")
    verdict = out.rstrip().splitlines()[-1]
    assert rc == int(regress), out
    assert "tests/test_b.py" in verdict and "mml-pytest-" in out, out
    if regress:
        for name in ("file", "tail", "long", "prefix", "kind", "new", "outside", "unexpected", "regression"):
            assert f"mergetests: UNPROVED tests/test_b.py::test_{name} (" in out, out
        assert "9 new:" in verdict and "1 shared:" in verdict, verdict
    else:
        assert "0 new; 9 shared:" in verdict and "UNPROVED" not in out, verdict


@pytest.mark.parametrize("workers", [0, 2])
def test_launcher_review_probe(repo, capsys, monkeypatch, workers):
    """Review probe and changed causes in the same selection, including imports during calls."""
    launcher(repo, monkeypatch, workers)
    prelude = """
import os, subprocess, tempfile
from pathlib import Path
root = str(Path.cwd())
"""
    # Each pair changes only the marked part. Keep the long mutation in the
    # middle so clipped, identical prefix/suffix text cannot prove equality.
    cases = {
        "constant": 'raise ValueError("bad")',
        "checkout": 'raise ValueError("no repo at " + root + "/bad")',
        "include": 'subprocess.run(["false", "-I" + root + "/include"], check=True)',
        "fixture": 'subprocess.run(["false", "-I" + str(tmp_path)], check=True)',
        "start": r'out = "start\n" + root + "/x.c:1: error: bad\n"; assert "fine" in out',
        "end": r'out = "bad at " + root + "\nend\n"; assert "fine" in out',
        "pid": r'out = f"bad\npid {os.getpid()}\n"; assert "fine" in out',
        "process": r'out = f"bad\n{os.getpid()}\n"; assert "fine" in out',
        "long": 'out = "a"*5000 + root + "/bad" + "b"*5000; assert "fine" in out',
        "scratch": '(Path(tempfile.mkdtemp()) / "bad").read_text()',
        "message": 'out = root + "/bad"; assert "fine" in out, out',
        "equal": 'out = root + "/bad"; assert out == ""',
    }

    def source(change):
        lines = [prelude]
        for name, body in cases.items():
            lines.append(f"def test_{name}(tmp_path): {body}")
            near = body
            if change:
                near = (body.replace('"/include"', '"/other"').replace("str(tmp_path)", 'str(tmp_path) + "/other"')
                        .replace("bad", "other"))
            lines.append(f"def test_{name}_near(tmp_path): {near}")
        return "\n".join(lines) + "\n"

    two_commits(repo, {"tools/mml_temp.py": (ROOT / "tools/mml_temp.py").read_text(),
                       "tests/test_a.py": "def test_import(): import nope_a\n", "tests/test_b.py": source(False),
                       "tests/test_c.py": "def test_import(): import nope_c\n"},
                {"tests/test_a.py": "def test_import(): import nope_b\n", "tests/test_b.py": source(True),
                 "tests/test_c.py": "def test_import(): import nope_c\n# tip\n"})
    rc, out = run(capsys, "--base-compare")
    assert rc == 1, out
    shared = {line.split()[-1] for line in out.splitlines() if line.startswith("mergetests: KNOWN ")}
    refused = {line.split()[2] for line in out.splitlines() if line.startswith("mergetests: UNPROVED ")}
    nodes = {"tests/test_b.py::test_" + name for name in cases}
    assert shared == nodes | {"tests/test_c.py::test_import"}, (shared, out[-3000:])
    assert refused == {node + "_near" for node in nodes} | {"tests/test_a.py::test_import"}, (refused, out[-3000:])
    print(workers, "shared", sorted(shared), "UNPROVED", sorted(refused))


def test_path_boundaries(monkeypatch):
    from pytest_hook import mergetests_hook as hook

    def key(root, text):
        monkeypatch.setattr(hook, "_home", root + "/home")
        return hook.failure_line(text, root, root + "/pytest", root + "/scratch", Path(root + "/pytest/test_x0"))

    for prefix in ("-I", "-L", "-B", "-DROOT=", "\\n", "\\r", "\\t", "'", ""):
        for path in ("", "/home", "/pytest", "/pytest/test_x0", "/scratch"):
            left, right = prefix + "/a" + path, prefix + "/b" + path
            for tail in ("", "\\n", "/file", ".", ")", ":"):
                assert key("/a", left + tail) == key("/b", right + tail)
                assert key("/a", left + tail) != key("/b", right + tail + "!")
            # A continued subdirectory can still have a known parent.
            for suffix in ("x", "0", "_", ".c", "-"):
                assert key("/a", left + suffix) != key("/b", right)
                if not path:
                    assert key("/a", left + suffix) != key("/b", right + suffix)
                assert key("/a", left + suffix) != key("/b", right + suffix + "2")
    for left, right in [(r"\npid 103", r"\npid 456"), (r"\r10:33:00", r"\r11:34:01"),
                        (r"\t1.2s", r"\t2.3s"), (r"\n127.0.0.1:46123", r"\n127.0.0.1:55200")]:
        assert key("/a", left) == key("/b", right)
        assert key("/a", left) != key("/b", right + "x")


def test_changed_diagnostic_twins():
    from random import Random
    from pytest_hook.mergetests_hook import failure_line

    rng = Random(2441)
    for trial in range(100):
        prefix = rng.choice(["-isystem", "--sysroot=", r"\n", "(", ""])
        paths = ["/workspace/lane", "/other/long/base"]
        rng.shuffle(paths)
        file = f"/unit_{rng.randrange(10000)}.c"
        first, second = paths
        expected = failure_line(prefix + first + file, first, None, None)
        for change in ("", "/other", "-extra", ".h"):
            actual = failure_line(prefix + second + file + change, second, None, None)
            assert (expected == actual) == (change == ""), (trial, prefix, file, change)


def test_logged_first_lines():
    """Replay mergetip.log diagnostics with two independent run contexts."""
    from pytest_hook.mergetests_hook import failure_line
    cases = [
        (2520073, "[Errno 2] No such file or directory: '{tmp}/test_an_interruption_stops_the0/kid-interrupt'"),
        (2606981, "fatal: Not a valid commit name 8698d0f06d66975517b7820edb54c812d27a50ff"),
        (2607175, "assert [] == ['expected/us...objdiff.json']"),
        (2695459, "/usr/bin/ld: {scratch}/{obj}: in function `leave_vulkan':"),
        (2695625, "[Errno 2] No such file or directory: '{root}/build/pc/desktop/applications/org.mml1.MegaManLegends.desktop'"),
        (2907917, "optionpairs: setup error: {root}/src/pc/features/options/option_checks.yaml: no entry for "
                  "['controls.crosshair_color', 'controls.crosshair_opacity', 'controls.crosshair_size', "
                  "'graphics.fix_flicker'], or one for no option: []"),
        (2928767, "add each to mt.SCANS (its prefixes) or NOT_SCANNERS (why not)"),
        (2937748, "tests/pc_steady.c:160:13: error: ‘to_scale’ defined but not used [-Werror=unused-function]"),
        (2937829, "Command '['{root}/build/pc/pc_launcher_demo', '--test']' timed out after 30 seconds"),
        (2938053, "--out {root}/build/pc/vram-test: {root}/build is a symbolic link, so the output is not under "
                  "build/ by its own spelling: every output of this tool is a plain file in a real directory tree under build/"),
        (2938102, "the scratch directory {root}/build/pc/vram-work: {root}/build is a symbolic link, so the output is not "
                  "under build/ by its own spelling: every output of this tool is a plain file in a real directory tree under build/"),
    ]
    runs = [
        ("/job/repo", "/job/t/mml-pytest-508pwlvh", 5, "ccY49BAF.o", "pid=124 09:50:30 127.0.0.1:46123 <X at 0xa829> 1.2s"),
        ("/job/base/tree", "/other/mml-pytest-jqpwtiui", 1, "ccJzQuf1.o", "pid=202 11:01:41 127.0.0.1:55200 <X at 0xbefe> 3.1s"),
    ]
    for number, template in cases:
        pair = []
        for root, scratch, worker, obj, volatile in runs:
            tmp = f"{scratch}/pytest/popen-gw{worker}"
            line = template.format(root=root, scratch=scratch, tmp=tmp, obj=obj)
            pair.append((failure_line(line, root, tmp, scratch), failure_line(line + " " + volatile, root, tmp, scratch)))
        assert pair[0] == pair[1] and all(pair[0]), number
        assert pair[0][0] != failure_line(line + " changed", root, tmp, scratch), number
        print(number, "same in both runs, changed cause refused")


@pytest.mark.parametrize("left,right", [
    ("/run/repo-1", "/run/repo-2"), ("/other/run/repo", "/run/repo"), ("/run/repo", "<root>"),
    ("/run/repo/data", "/run/repo/other"), ("0x1000", "0x2000"), ("timeout 30 seconds", "timeout 31 seconds"),
    ("port 80", "port 81"), ("127.0.0.1:8080", "127.0.0.1:8081"), ("pidfile 1", "pidfile 2"),
    ("12:99:00", "12:98:00"), ("assert 43 == 2", "assert 42 == 2"),
    ("/run/repo/pid=123", "/run/repo/pid=456"), ("/outside/1.2s", "/outside/2.3s"),
    ("/outside/09:00:00", "/outside/10:00:00"), ("/outside/127.0.0.1:46123", "/outside/127.0.0.1:55200"),
    ("timed out after 1.0 seconds", "timed out after 2.0 seconds"), ("timeout 1.0s", "timeout 2.0s"),
    ("rapid 123", "rapid 456"), ("pid 12a", "pid 34a"), ("pid 12.py", "pid 34.py"),
    ("/scratch/tmpabcdefgh/x", "/scratch/x"),
    ("/scratch/tmpabcdefgh/x", "/scratch/tmpabcdefgh/y"),
    ("/scratch/dir/tmpabcdefgh/x", "/scratch/dir/tmpijklmnop/x"),
    ("/scratch/tmpabcdefgh0/x", "/scratch/tmpijklmnop0/x"),
    ("/scratch/tmpabcdefgh", "/scratch/tmpijklmnop"),
    ("/scratch/ccY49BAF.o", "/scratch/ccJzQuf1.o"),
])
def test_keep_literals(left, right):
    from pytest_hook.mergetests_hook import failure_line
    assert failure_line(left, "/run/repo", None, "/scratch") != failure_line(right, "/run/repo", None, "/scratch")


@pytest.mark.parametrize("workers", [0, 2])
@pytest.mark.parametrize("error", [
    "import nope_c",
    "raise ValueError('changed cause\\nsame last line')",
    "import pytest\n@pytest.mark.parametrize('a,b', [(1,)])\ndef test_bad(a,b): pass",
])
def test_collection_never_counts_as_shared(repo, capsys, monkeypatch, workers, error):
    launcher(repo, monkeypatch, workers)
    two_commits(repo, {"tools/mml_temp.py": (ROOT / "tools/mml_temp.py").read_text(),
                       "tests/test_a.py": error.replace("changed", "original"), "tests/test_b.py": FAIL},
                {"tests/test_a.py": error + "\n# tip\n", "tests/test_b.py": FAIL + "# tip\n"})
    rc, out = run(capsys, "--base-compare")
    assert rc and "tests/test_a.py" in out and "mergetests: KNOWN" not in out, out


@pytest.mark.parametrize("workers", [0, 8])
def test_retry_after_last_result_preserves_failure_proof(repo, capsys, monkeypatch, workers):
    import merge_parts
    launcher(repo, monkeypatch, workers)
    two_commits(repo, {"tools/mml_temp.py": (ROOT / "tools/mml_temp.py").read_text(),
                       "tests/test_a.py": PASS + FAIL}, {"tests/test_a.py": "# tip\n" + PASS + FAIL})
    for name in ("PART", "PRIOR", "JOURNAL"):
        monkeypatch.setattr(mt, name, getattr(mt, name))
    journal = repo.parent / "progress"
    def attempt(rows):
        return merge_parts.worker("base", ["tests/test_a.py"], rows, journal)
    assert attempt([]) == 0
    rows = [json.loads(line) for line in journal.read_text().splitlines()]
    assert attempt(rows) == 0
    assert not mt.read_rows([json.loads(line) for line in journal.read_text().splitlines()], False)[1]
    failed = next(row for row in rows if row[0] == "done" and row[2] == "failed")
    failed[3] = ""
    assert attempt(rows) != 0
    assert "UNPROVED tests/test_a.py::test_bad" in capsys.readouterr().out
