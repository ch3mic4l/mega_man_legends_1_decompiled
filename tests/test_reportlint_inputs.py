"""reportlint --list-inputs (m7-reportmjs1): the files outside git a lint reads, against the files a real run opens; and
tools/mjs/reportlint_job.py: the text-only guard, the staging folder, and the job's entry giving the same lint output as a local
run after the lane's layout is rebuilt from the staged copies alone."""
import json
import os
from pathlib import Path
import shutil
import subprocess
import sys

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path[:0] = [str(ROOT / "tools"), str(ROOT / "tools" / "mjs")]
import reportlint as rp  # noqa: E402
import reportlint_entry as entry  # noqa: E402
import reportlint_job as rj  # noqa: E402
import run as mjsrun  # noqa: E402


def git(cwd, *args):
    return subprocess.run(["git", "-c", "user.name=t", "-c", "user.email=t@t", *map(str, args)], cwd=cwd, check=True,
                          capture_output=True, text=True).stdout.strip()


def commit(tree, path, text, subject):
    (tree / path).parent.mkdir(parents=True, exist_ok=True)
    (tree / path).write_text(text)
    git(tree, "add", path)
    git(tree, "commit", "-qm", subject)
    return git(tree, "rev-parse", "HEAD")


@pytest.fixture
def lane(tmp_path):
    """A main worktree (master) and a lane worktree (lane9), each with a `.team/`; the task's report in main's `.team/`."""
    main, tree = tmp_path / "main", tmp_path / "lane"
    main.mkdir()
    git(main, "init", "-q", "-b", "master")
    (main / ".gitignore").write_text(".team/\nbuild/\n")
    commit(main, "docs/claims.md", "| lane | scope | state |\n|---|---|---|\n", "base")
    git(main, "worktree", "add", "-q", "-b", "lane9", tree)
    commit(tree, "docs/claims.md", "| lane | scope | state |\n|---|---|---|\n| lane9 | m7-v r1 (task): x | live |\n",
           "[docs] claims: lane9 m7-v live")
    tested = commit(tree, "a.txt", "one\n", "[tools] m7-x r1: the tool")
    commit(tree, "b.txt", "two\n", "[tools] later work")            # no task id: reportlint reads the lane's reports
    mteam, lteam = main / ".team", tree / ".team"
    mteam.mkdir()
    lteam.mkdir()
    (lteam / "m7-x-r1-make-check.txt").write_text("# check: make check\nmake check: OK\n")       # retained run [K1-K3]
    (lteam / "fm-tip.txt").write_text("fakematch: 0 findings\n")                               # attachment
    (lteam / "probe.log").write_text("S 1 life=3\nend 1 life=3\n")                                 # Evidence: log [V1]
    (mteam / "m7-y-r1-report.md").write_text(f"Worktree: {tree}, branch lane9, tip {tested}\nSTATUS: DONE\n")
    (mteam / "m7-w-r1-report.md").write_text("# a draft with no Worktree line\n")
    (mteam / "m7-w-r1-task.md").write_text(f"Work in `{tree}`.\n")                                 # names the lane
    (mteam / "m7-z-r1-report.md").write_text(f"Worktree: {tmp_path / 'other'}, branch other, tip {tested}\n")
    (mteam / "m7-q-r1-report.md").write_text("# another lane's draft\n")
    (mteam / "m7-q-r1-task.md").write_text("Work elsewhere.\n")
    (mteam / "m7-v-r1-task.md").write_text("A task under way.\n")
    brief = mteam / "m7-x-r1-task.md"
    brief.write_text("# Task m7-x\nChecks: `make check`.\n")
    report = mteam / "m7-x-r1-report.md"
    report.write_text(f"Worktree: {tree}, branch lane9, tip {tested}\n# m7-x r1 report\n## Summary\n- done\n"
                      f"- make check: OK (`.team/m7-x-r1-make-check.txt`)\n- fakematch: see `.team/fm-tip.txt`\n"
                      f"Evidence: .team/probe.log: life@end=3\n"
                      f"Tested: {tested} (make check)\nSTATUS: DONE\n")
    return {"main": main, "tree": tree, "report": report, "brief": brief, "tmp": tmp_path}


OPENED = []


def _hook(event, args):
    if event == "open" and OPENED and isinstance(args[0], (str, bytes, os.PathLike)):
        OPENED[0].add(os.path.abspath(os.fsdecode(args[0])))


sys.addaudithook(_hook)


def opened_by_lint(lane, monkeypatch):
    seen = set()
    monkeypatch.chdir(lane["tree"])
    OPENED.append(seen)
    try:
        rp.lint(str(lane["report"]), str(lane["brief"]), lane["tree"])
    finally:
        OPENED.clear()
    tmp = str(lane["tmp"]) + os.sep
    return {Path(p) for p in seen if p.startswith(tmp) and "/.git" not in p[len(tmp) - 1:] and Path(p).is_file()}


def test_list_inputs_matches_what_a_run_opens(lane, monkeypatch):
    monkeypatch.delenv("MML_FARM", raising=False)
    listed = set(rp.list_inputs(lane["report"], lane["brief"], lane["tree"]))
    opened = opened_by_lint(lane, monkeypatch)
    mteam = lane["main"] / ".team"
    # read only to rule them out: another lane's report (first line) and the brief of a draft without a Worktree line
    ruled_out = {mteam / "m7-z-r1-report.md", mteam / "m7-q-r1-report.md", mteam / "m7-q-r1-task.md"}
    # tested with is_file() only (briefed_claims: a task under way on the lane), never opened
    stat_only = {mteam / "m7-v-r1-task.md"}
    assert opened - ruled_out <= listed, sorted(opened - ruled_out - listed)
    assert listed - stat_only <= opened, sorted(listed - stat_only - opened)
    assert stat_only <= listed
    assert not ruled_out & listed
    assert {lane["report"], lane["brief"], lane["tree"] / ".team/fm-tip.txt", lane["tree"] / ".team/probe.log",
            lane["tree"] / ".team/m7-x-r1-make-check.txt", mteam / "m7-y-r1-report.md", mteam / "m7-w-r1-report.md",
            mteam / "m7-w-r1-task.md"} <= listed


def test_list_inputs_cli(lane, capsys):
    assert rp.main([str(lane["report"]), "--brief", str(lane["brief"]), "--tree", str(lane["tree"]), "--list-inputs"]) == 0
    out = capsys.readouterr().out.splitlines()
    assert str(lane["report"]) in out and all(Path(x).is_absolute() for x in out)
    with pytest.raises(SystemExit):
        rp.main([str(lane["report"]), "--list-inputs", "--pre-review"])


def test_list_inputs_names_release_results_outside_team(lane):
    run = lane["tree"] / "build/pc/release-check/run-a"
    run.mkdir(parents=True)
    (run / "results.json").write_text("{}")
    text = lane["report"].read_text().replace("STATUS:", "release check 1/1: build/pc/release-check/run-a/results.json\nSTATUS:")
    lane["report"].write_text(text)
    listed = rp.list_inputs(lane["report"], lane["brief"], lane["tree"])
    assert run / "results.json" in listed
    with pytest.raises(rj.Refused, match="not under a .team/ folder"):
        rj.guard(listed)


@pytest.mark.parametrize("case", ["symlink", "no-team", "suffix", "size", "nul", "disks", "relative"])
def test_guard_refuses(tmp_path, monkeypatch, case):
    monkeypatch.setattr(rj, "MAX_FILE", 64)
    team = tmp_path / ".team"
    team.mkdir()
    p = team / "a.md"
    p.write_text("text\n")
    if case == "symlink":
        real = tmp_path / "elsewhere.md"
        real.write_text("x\n")
        p.unlink()
        p.symlink_to(real)
    elif case == "no-team":
        p = tmp_path / "a.md"
        p.write_text("x\n")
    elif case == "suffix":
        p = team / "a.json"
        p.write_text("{}")
    elif case == "size":
        p.write_bytes(b"x" * (rj.MAX_FILE + 1))
    elif case == "nul":
        p.write_bytes(b"a\0b")
    elif case == "disks":
        p = tmp_path / "disks" / ".team" / "a.md"
        p.parent.mkdir(parents=True)
        p.write_text("x\n")
    elif case == "relative":
        p = Path(".team/a.md")
    with pytest.raises(rj.Refused):
        rj.guard([p])


def test_guard_accepts_team_text(tmp_path):
    team = tmp_path / "x" / ".team"
    team.mkdir(parents=True)
    paths = [team / "a.md", team / "b.txt", team / "c.log", team / "d.out"]
    for p in paths:
        p.write_text("ok\n")
    rj.guard(paths)


class Args:
    def __init__(self, lane, **kw):
        self.report, self.brief, self.tree = str(lane["report"]), str(lane["brief"]), str(lane["tree"])
        self.pre_review, self.rev, self.linter, self.head = False, None, None, None
        self.__dict__.update(kw)


def test_plan_key_is_stable_and_follows_content(lane, monkeypatch):
    monkeypatch.chdir(lane["tree"])
    job, inputs, key = rj.plan(Args(lane))
    assert rj.plan(Args(lane))[2] == key
    assert job["branch"] == "lane9" and job["main_branch"] == "master" and set(job["heads"]) == {"master", "lane9"}
    assert job["ref"] == "refs/mjs/reportlint-" + key
    (lane["tree"] / ".team/fm-tip.txt").write_text("fakematch: 1 finding\n")
    assert rj.plan(Args(lane))[2] != key
    assert rj.plan(Args(lane, pre_review=True))[0]["argv"][-1] == "--pre-review"


def test_staged_job_gives_the_local_result(lane, monkeypatch, tmp_path, capfd):
    """Stage and publish (to a local stand-in for /mjs/repos), move the lane away, rebuild it with the job's entry from the
    staged copies alone, and compare reportlint's output with the run on the original lane."""
    monkeypatch.delenv("MML_FARM", raising=False)
    monkeypatch.chdir(lane["tree"])
    rc0 = rp.main([str(lane["report"]), "--brief", str(lane["brief"]), "--tree", str(lane["tree"])])
    local = capfd.readouterr().out
    share = tmp_path / "share"
    monkeypatch.setattr(mjsrun, "SHARE", share)
    monkeypatch.setattr(mjsrun, "image_tag", lambda: "localhost/mml-job:test")
    monkeypatch.setattr(rj, "STAGE_ROOT", tmp_path / "stage")
    monkeypatch.setenv("HOME", str(tmp_path / "home"))
    monkeypatch.setattr(rj, "ROOT", lane["tree"])                  # the linter revision: the fixture's own HEAD
    job, inputs, key = rj.plan(Args(lane))
    folder = rj.stage(job, inputs, key)
    rj.publish(job)
    assert sorted(p.relative_to(folder) for p in folder.rglob("*") if p.is_file()) == sorted(
        [Path("entry.py"), Path("job.json")] + [Path("files") / str(p)[1:] for p in inputs])
    monkeypatch.chdir(tmp_path)
    for d in (lane["main"], lane["tree"]):
        shutil.move(d, tmp_path / ("moved-" + d.name))
    monkeypatch.setattr(entry, "MIRROR", "file://" + str(share / "mml.git"))
    monkeypatch.setattr(entry, "linter_script", lambda _linter: ROOT / "tools/reportlint.py")
    (tmp_path / "jobtmp").mkdir()
    monkeypatch.setenv("TMPDIR", str(tmp_path / "jobtmp"))
    rc = entry.main(folder)
    out = capfd.readouterr().out
    body = out.split("reportlint-job: begin\n", 1)[1].rsplit("reportlint-job: exit=", 1)[0]
    assert rc == rc0 and body == local
    rebuilt = tmp_path / "jobtmp" / "root" / lane["tree"].relative_to("/")
    assert git(rebuilt, "rev-parse", "--abbrev-ref", "HEAD") == "lane9"
    assert git(tmp_path / "jobtmp" / "root" / lane["main"].relative_to("/"), "symbolic-ref", "--short", "HEAD") == "master"
    assert not lane["tree"].exists()                                 # the job read only its own rebuilt copy


def test_result_reads_the_markers(monkeypatch):
    log = "x\nreportlint-job: begin\nreportlint: advisory\nreportlint: 0 findings\nreportlint-job: exit=0\n"
    monkeypatch.setattr(rj.subprocess, "run", lambda *a, **k: subprocess.CompletedProcess(a, 0, stdout=log))
    assert rj.result("J") == (["reportlint: advisory", "reportlint: 0 findings"], 0)
    monkeypatch.setattr(rj.subprocess, "run", lambda *a, **k: subprocess.CompletedProcess(a, 0, stdout="clone failed\n"))
    assert rj.result("J")[1] is None


def test_refused_input_submits_nothing(lane, monkeypatch, capsys):
    calls = []
    monkeypatch.setattr(rj, "submit", lambda *a: calls.append(a))
    (lane["tree"] / "build").mkdir()
    (lane["tree"] / "build/x.log").write_text("S 1 life=3\n")
    text = lane["report"].read_text().replace("STATUS:", "Evidence: build/x.log: life@1=3\nSTATUS:")
    lane["report"].write_text(text)
    assert rj.main([str(lane["report"]), "--brief", str(lane["brief"]), "--tree", str(lane["tree"])]) == 2
    assert "MJS GAP" in capsys.readouterr().err and not calls


def test_job_json_names_no_staged_text(lane, monkeypatch, tmp_path):
    monkeypatch.chdir(lane["tree"])
    monkeypatch.setattr(rj, "STAGE_ROOT", tmp_path / "stage")
    job, inputs, key = rj.plan(Args(lane))
    folder = rj.stage(job, inputs, key)
    meta = json.loads((folder / "job.json").read_text())
    assert "fakematch: 0 findings" not in json.dumps(meta)


def test_failed_publish_leaves_no_staging(lane, monkeypatch, tmp_path):
    monkeypatch.chdir(lane["tree"])
    monkeypatch.setattr(rj, "STAGE_ROOT", tmp_path / "stage")

    def refuse(_job):
        raise subprocess.CalledProcessError(1, ["git", "push"])
    monkeypatch.setattr(rj, "publish", refuse)
    assert rj.main([str(lane["report"]), "--brief", str(lane["brief"]), "--tree", str(lane["tree"])]) == 2
    assert not any((tmp_path / "stage").iterdir())


def test_pathroot_maps_host_paths_only_when_set(tmp_path, monkeypatch):
    import pathroot
    assert pathroot.job("/home/u/x") == Path("/home/u/x")
    pathroot.set_root(tmp_path)
    try:
        root = Path(os.path.realpath(tmp_path))
        assert pathroot.job("/home/u/x") == root / "home/u/x"
        assert pathroot.job(root / "a") == root / "a"                   # already under the root
        assert pathroot.job("rel/x") == Path("rel/x")
        assert pathroot.host(root / "home/u/x") == Path("/home/u/x")
        monkeypatch.setenv("HOME", str(root / "home/u"))
        assert pathroot.expand("~/MML1/.team/a.txt") == root / "home/u/MML1/.team/a.txt"
    finally:
        pathroot.set_root(None)


def test_stage_reuses_a_complete_folder(lane, monkeypatch, tmp_path):
    monkeypatch.chdir(lane["tree"])
    monkeypatch.setattr(rj, "STAGE_ROOT", tmp_path / "stage")
    job, inputs, key = rj.plan(Args(lane))
    folder = rj.stage(job, inputs, key)
    marker = folder / "files" / "kept"
    marker.write_text("x")
    assert rj.stage(job, inputs, key) == folder and marker.exists()
