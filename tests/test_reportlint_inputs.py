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


def test_plan_key_follows_the_publish_form(lane, monkeypatch):
    """m7-mirrorpush1: the way the commits are published is in job.json and the key, so a one-ref submission never shares a
    ref or an MJS job with an older one-ref-per-branch one of the same report."""
    monkeypatch.chdir(lane["tree"])
    job, _inputs, key = rj.plan(Args(lane))
    assert job["publish"] == rj.PUBLISH_FORMAT == 2 and job["ref"] == "refs/mjs/reportlint-" + key
    monkeypatch.setattr(rj, "PUBLISH_FORMAT", 3)
    assert rj.plan(Args(lane))[2] != key


def test_auto_tree_uses_report_worktree(lane):
    spec, _, _ = rj.plan(Args(lane, tree=None))
    assert spec["tree"] == str(lane["tree"])
    assert spec["main"] == str(lane["main"])


@pytest.mark.parametrize("directory_link", [False, True])
def test_shared_team_links_stage_resolved_text(lane, monkeypatch, tmp_path, directory_link):
    shared = lane["main"] / ".team"
    monkeypatch.setattr(rj, "SHARED_TEAM", shared)
    team = lane["tree"] / ".team"
    if directory_link:
        for p in team.iterdir():
            shutil.move(p, shared / p.name)
        team.rmdir()
        team.symlink_to(shared, target_is_directory=True)
    else:
        p = team / "fm-tip.txt"
        target = shared / p.name
        p.rename(target)
        p.symlink_to(target)
    monkeypatch.setattr(rj, "STAGE_ROOT", tmp_path / "stage")
    spec, inputs, key = rj.plan(Args(lane))
    target = shared / "fm-tip.txt"
    assert target in inputs and team / "fm-tip.txt" not in inputs
    folder, _ = rj.stage(spec, inputs, key)
    assert (folder / "files" / str(team / "fm-tip.txt")[1:]).read_bytes() == target.read_bytes()
    assert not any(p.is_symlink() for p in folder.rglob("*"))


def test_shared_link_still_guards_target_contents(lane, monkeypatch):
    shared = lane["main"] / ".team"
    monkeypatch.setattr(rj, "SHARED_TEAM", shared)
    target = shared / "bad.txt"
    target.write_bytes(b"bad\0text")
    p = lane["tree"] / ".team/fm-tip.txt"
    p.unlink()
    p.symlink_to(target)
    with pytest.raises(rj.Refused, match="NUL"):
        rj.plan(Args(lane))


def test_staged_job_gives_the_local_result(lane, monkeypatch, tmp_path, capfd):
    """Stage and publish (to a local stand-in for /mjs/repos), move the lane away, rebuild it with the job's entry from the
    staged copies alone, and compare reportlint's output with the run on the original lane."""
    staged_vs_local(lane, monkeypatch, tmp_path, capfd)


def staged_vs_local(lane, monkeypatch, tmp_path, capfd, compare=True, script=None, outcome=None):
    """-> (the local reportlint output, the staged job's) after asserting they are equal (the verdict on the job's
    `reportlint-job: exit=N` line and the text). SCRIPT: the linter the entry runs (default the real reportlint); OUTCOME: a
    list that gets (the entry's job exit, the verdict on its exit line, its stdout)."""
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
    folder, fresh = rj.stage(job, inputs, key)
    assert fresh
    rj.publish(job)
    assert sorted(p.relative_to(folder) for p in folder.rglob("*") if p.is_file()) == sorted(
        [Path("entry.py"), Path("job.json")] + [Path("files") / str(p)[1:] for p in inputs])
    monkeypatch.chdir(tmp_path)
    for d in (lane["main"], lane["tree"]):
        shutil.move(d, tmp_path / ("moved-" + d.name))
    monkeypatch.setattr(entry, "MIRROR", "file://" + str(share / "mml.git"))
    monkeypatch.setattr(entry, "linter_script", lambda _linter: script or ROOT / "tools/reportlint.py")
    (tmp_path / "jobtmp").mkdir()
    monkeypatch.setenv("TMPDIR", str(tmp_path / "jobtmp"))
    rc = entry.main(folder)
    out = capfd.readouterr().out
    body = out.split("reportlint-job: begin\n", 1)[1].rsplit("reportlint-job: exit=", 1)[0]
    verdict = int(out.rsplit("reportlint-job: exit=", 1)[1].split()[0])
    if outcome is not None:
        outcome.append((rc, verdict, out))
    if compare:
        # m7-lintverdict1: the lint's code travels on the exit line; the job itself exits 0 once the lint gave a verdict
        assert verdict == rc0 and rc == 0 and body == local
    rebuilt = tmp_path / "jobtmp" / "root" / lane["tree"].relative_to("/")
    assert git(rebuilt, "rev-parse", "--abbrev-ref", "HEAD") == "lane9"
    assert git(tmp_path / "jobtmp" / "root" / lane["main"].relative_to("/"), "symbolic-ref", "--short", "HEAD") == "master"
    assert not lane["tree"].exists()                                 # the job read only its own rebuilt copy
    return local, body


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
    folder, _ = rj.stage(job, inputs, key)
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
    folder, fresh = rj.stage(job, inputs, key)
    assert fresh
    marker = folder / "files" / "kept"
    marker.write_text("x")
    assert rj.stage(job, inputs, key) == (folder, False) and marker.exists()


def doc_citing(lane, log):
    """Commit a docs/ file on the lane whose `Evidence:` line names LOG, and point the report's review range and Tested line
    at that commit (m7-reportmjs1fix1, review P2 #2: a log cited only by a changed document)."""
    base = git(lane["main"], "rev-parse", "HEAD")
    tip = commit(lane["tree"], "docs/proof.md", f"# proof\nEvidence: {log}: life@end=3\n", "[docs] m7-x r1: proof")
    text = lane["report"].read_text().splitlines(keepends=True)
    text = [x for x in text if not x.startswith(("Tested:", "Worktree:"))]
    text.insert(0, f"Worktree: {lane['tree']}, branch lane9, tip {tip}\n")
    text.insert(-1, f"Review range: {base}..{tip}\nTested: {tip} (make check)\n")
    lane["report"].write_text("".join(text))
    return tip


def test_list_inputs_stages_evidence_cited_by_a_changed_doc(lane, monkeypatch, tmp_path, capfd):
    proof = lane["tree"] / ".team/doc-proof.log"
    proof.write_text("S pass=1 life=3\nend pass=1 life=3\n")
    doc_citing(lane, ".team/doc-proof.log")
    monkeypatch.delenv("MML_FARM", raising=False)
    listed = set(rp.list_inputs(lane["report"], lane["brief"], lane["tree"]))
    assert proof in listed
    assert proof in opened_by_lint(lane, monkeypatch)                  # the real lint reads it
    local, staged = staged_vs_local(lane, monkeypatch, tmp_path, capfd)
    assert "doc-proof.log" not in local                                  # no V1 finding about it, local or staged


def test_changed_doc_citing_a_log_outside_team_hits_the_guard(lane, monkeypatch):
    (lane["tree"] / "build").mkdir()
    (lane["tree"] / "build/doc-proof.log").write_text("S 1 life=3\nend 1 life=3\n")
    doc_citing(lane, "build/doc-proof.log")
    monkeypatch.chdir(lane["tree"])
    assert lane["tree"] / "build/doc-proof.log" in rp.list_inputs(lane["report"], lane["brief"], lane["tree"])
    with pytest.raises(rj.Refused, match="not under a .team/ folder"):
        rj.plan(Args(lane))


def test_absolute_host_doc_evidence_is_unstaged_and_unchecked(lane, monkeypatch, tmp_path, capfd):
    proof = tmp_path / "host-build/probe.log"
    proof.parent.mkdir()
    proof.write_text("S pass=1 life=3\nend pass=1 life=3\n")
    doc_citing(lane, str(proof))
    spec, inputs, _ = rj.plan(Args(lane))
    assert proof not in inputs
    assert str(proof) in spec["unchecked_evidence"]
    # --path-root under an empty folder models the isolated clone (the host file stays: m7-toolcarry8 refuses a cited host
    # log that is gone). The unchecked note comes only from the submit's list (--unchecked-evidence, m7-toolcarry9): the
    # same clone without it keeps the missing log a finding.
    from pathroot import set_root
    try:
        monkeypatch.chdir(lane["tree"])
        set_root(tmp_path / "absent-root")
        notes = []
        found = rp.lint_text(lane["report"].read_text(), lane["brief"].read_text(), lane["tree"],
                             report_path=lane["report"], notes=notes, unchecked_evidence=[str(proof)])
        assert any(rule == "V1" and str(proof) in msg and "unchecked" in msg for rule, _, msg in notes)
        assert not any(rule == "V1" and str(proof) in msg for rule, _, msg in found)
        notes = []
        found = rp.lint_text(lane["report"].read_text(), lane["brief"].read_text(), lane["tree"],
                             report_path=lane["report"], notes=notes)
        assert not any(rule == "V1" and str(proof) in msg for rule, _, msg in notes)
        assert any(rule == "V1" and str(proof) in msg and "is not there" in msg for rule, _, msg in found)
    finally:
        set_root(None)
    # Exercise actual staging and job entry, not just the guard/planner.
    local, staged = staged_vs_local(lane, monkeypatch, tmp_path, capfd, compare=False)
    assert "reportlint: unchecked [V1]" in staged and str(proof) in staged
    assert "host evidence not staged, unchecked, not a pass" in staged
    # The job lists job.json's unchecked_evidence itself, inside the lines --wait prints (m7-toolcarry8).
    assert (f"reportlint-job: unchecked [V1] evidence {proof}: host log cited by a changed document, not staged; "
            "unchecked, not a pass\n") in staged


@pytest.mark.parametrize("flag", [False, True], ids=["no-flag", "flag-names-another-log"])
def test_host_run_missing_absolute_log_stays_a_finding(lane, monkeypatch, flag):
    """m7-toolcarry9: a host lint (no --path-root) never demotes a finding to a note: a changed doc citing an absolute host
    log that is gone stays a [V1] finding, with no flag and with a flag naming some other log; main() parses the flag."""
    gone = lane["tmp"] / "host-build/gone.log"
    doc_citing(lane, str(gone))
    monkeypatch.chdir(lane["tree"])
    other = [str(lane["tmp"] / "host-build/other.log")] if flag else []
    notes = []
    found = rp.lint_text(lane["report"].read_text(), lane["brief"].read_text(), lane["tree"],
                         report_path=lane["report"], notes=notes, unchecked_evidence=other)
    assert any(rule == "V1" and str(gone) in msg and "is not there" in msg for rule, _, msg in found)
    assert not any(str(gone) in msg for _, _, msg in notes)
    seen = {}
    monkeypatch.setattr(rp, "lint_text", lambda *a, **k: seen.update(k) or [])
    argv = [str(lane["report"]), "--brief", str(lane["brief"]), "--tree", str(lane["tree"])]
    for path in other:
        argv += ["--unchecked-evidence", path]
    rp.main(argv)
    assert seen["unchecked_evidence"] == other


def test_missing_absolute_host_doc_evidence_is_refused(lane, monkeypatch):
    """m7-toolcarry8 (lane3carry6 review P3 #2): a changed doc citing an absolute host log that is not there is refused before
    any submit, never turned into an unchecked note."""
    gone = lane["tmp"] / "host-build/typo.log"
    doc_citing(lane, str(gone))
    monkeypatch.chdir(lane["tree"])
    with pytest.raises(rj.Refused, match="not a file on the host"):
        rj.plan(Args(lane))


def test_report_citing_the_same_host_log_keeps_it_guarded(lane, monkeypatch):
    """m7-toolcarry8 (lane3carry6 review P3 #2, `:124`): an absolute log the report's own Evidence line cites stays an input,
    so the guard names it, rather than the job saying it is not there."""
    proof = lane["tmp"] / "host-build/probe.log"
    proof.parent.mkdir()
    proof.write_text("S pass=1 life=3\nend pass=1 life=3\n")
    doc_citing(lane, str(proof))
    text = lane["report"].read_text().replace("Evidence: .team/probe.log", f"Evidence: {proof}")
    lane["report"].write_text(text)
    monkeypatch.chdir(lane["tree"])
    with pytest.raises(rj.Refused, match="not under a .team/ folder"):
        rj.plan(Args(lane))


def _with_extra_input(monkeypatch, *extra):
    """Make reportlint's discovery list EXTRA too: the links below then reach plan()'s own link branch."""
    listed = rj.reportlint.list_inputs
    monkeypatch.setattr(rj.reportlint, "list_inputs", lambda *a, **k: listed(*a, **k) + list(extra))


@pytest.mark.parametrize("case", ["target-outside-shared", "bad-suffix", "under-disks", "not-team"])
def test_plan_refuses_links_its_alias_rule_does_not_allow(lane, monkeypatch, case):
    """m7-toolcarry8 (lane3carry6 review P3 #1): plan() resolves links before guard(), so its own four conditions decide;
    each refused kind goes through plan()."""
    shared = lane["main"] / ".team"
    monkeypatch.setattr(rj, "SHARED_TEAM", shared)
    elsewhere = lane["tmp"] / "elsewhere"
    elsewhere.mkdir()
    target = {"target-outside-shared": elsewhere / "x.txt", "bad-suffix": shared / "x.bin"}.get(case, shared / "x.txt")
    target.write_text("text\n")
    link = {"target-outside-shared": lane["tree"] / ".team/x.txt", "bad-suffix": lane["tree"] / ".team/x.bin",
            "under-disks": lane["tree"] / "disks/.team/x.txt", "not-team": lane["tree"] / "build/x.txt"}[case]
    link.parent.mkdir(parents=True, exist_ok=True)
    link.symlink_to(target)
    _with_extra_input(monkeypatch, link)
    monkeypatch.chdir(lane["tree"])
    with pytest.raises(rj.Refused, match="reached through a symlink"):
        rj.plan(Args(lane))


def test_plan_allows_a_team_alias_into_the_shared_team(lane, monkeypatch):
    """The allowed counterpart: a lane `.team/` text link into the shared .team is staged at its target, aliased back."""
    shared = lane["main"] / ".team"
    monkeypatch.setattr(rj, "SHARED_TEAM", shared)
    target = shared / "x.md"
    target.write_text("text\n")
    link = lane["tree"] / ".team/x.md"
    link.symlink_to(target)
    _with_extra_input(monkeypatch, link)
    monkeypatch.chdir(lane["tree"])
    job, inputs, _ = rj.plan(Args(lane))
    assert target in inputs and link not in inputs
    assert job["aliases"] == {str(link)[1:]: str(target)[1:]}


# Staging kept unless MJS confirms the job over (m7-reportmjs1fix1, review P2 #1).

def staged_folder(lane, monkeypatch, tmp_path):
    monkeypatch.chdir(lane["tree"])
    monkeypatch.setattr(rj, "STAGE_ROOT", tmp_path / "stage")
    job, inputs, key = rj.plan(Args(lane))
    return rj.stage(job, inputs, key)[0], key


def mjs_stub(monkeypatch, states, listing=None, fail=False):
    """rj.subprocess.run answering `mjs status J --json` from STATES ({id: state}; a missing id fails) and `mjs ls -a --json`
    from LISTING ([(id, key)]; None fails). FAIL: every mjs call exits 1."""
    real = subprocess.run

    def run(args, *a, **k):
        if args[0] != "mjs":
            return real(args, *a, **k)
        if fail:
            return subprocess.CompletedProcess(args, 1, stdout="", stderr="mjs: cannot reach the coordinator")
        if args[1] == "status" and args[2] in states:
            st = states[args[2]]
            return subprocess.CompletedProcess(args, 0, stdout=json.dumps(
                {"id": args[2], "state": st, "active": st in ("starting", "running")}))
        if args[1] == "ls" and listing is not None:
            return subprocess.CompletedProcess(args, 0, stdout=json.dumps(
                [{"id": i, "key": "mml-reportlint-" + k, "state": "x"} for i, k in listing]))
        return subprocess.CompletedProcess(args, 1, stdout="", stderr="no such job")
    monkeypatch.setattr(rj.subprocess, "run", run)


def test_cleanup_keeps_staging_when_status_is_unknown(lane, monkeypatch, tmp_path, capsys):
    folder, _ = staged_folder(lane, monkeypatch, tmp_path)
    monkeypatch.setattr(rj, "wait", lambda _j: 0)
    monkeypatch.setattr(rj, "status", lambda _j: None)
    rj.cleanup("J", folder)
    assert folder.is_dir() and str(folder.parent) in capsys.readouterr().err


@pytest.mark.parametrize("state", ["queued", "running", "lost", None])
def test_cleanup_keeps_staging_when_the_lookup_fails_or_the_job_is_not_over(lane, monkeypatch, tmp_path, state):
    folder, _ = staged_folder(lane, monkeypatch, tmp_path)
    monkeypatch.setattr(rj, "wait", lambda _j: 1)                      # the waiter failed too
    mjs_stub(monkeypatch, {"J": state} if state else {}, fail=state is None)
    rj.cleanup("J", folder)
    assert folder.is_dir()


@pytest.mark.parametrize("state", ["done", "failed", "cancelled"])
def test_cleanup_removes_staging_on_a_confirmed_end(lane, monkeypatch, tmp_path, state):
    folder, _ = staged_folder(lane, monkeypatch, tmp_path)
    monkeypatch.setattr(rj, "wait", lambda _j: 0)
    mjs_stub(monkeypatch, {"J": state})
    rj.cleanup("J", folder)
    assert not folder.parent.exists()


def test_sweep_keeps_unknown_and_removes_ended(lane, monkeypatch, tmp_path):
    monkeypatch.setattr(rj, "STAGE_ROOT", tmp_path / "stage")
    for name in ("a", "b", "c"):
        (tmp_path / "stage" / name).mkdir(parents=True)
        (tmp_path / "stage" / name / "job-id").write_text(name.upper() + "\n")
    mjs_stub(monkeypatch, {"A": "done", "B": "running"})               # C: the lookup fails
    rj.sweep()
    assert sorted(p.name for p in (tmp_path / "stage").iterdir()) == ["b", "c"]


@pytest.mark.parametrize("first, kept", [("running", True), ("queued", True), (None, True), ("done", False)])
def test_failed_repeat_submit_keeps_a_live_first_submit_staging(lane, monkeypatch, tmp_path, first, kept):
    """A second submission of the same key reuses the folder; its submit fails. The first submission's job (same key) is read
    back: live or unreadable keeps the folder, a confirmed end removes it."""
    folder, key = staged_folder(lane, monkeypatch, tmp_path)           # the first submission's folder
    monkeypatch.setattr(rj, "publish", lambda _job: "localhost/mml-job:test")

    def refuse(*_a):
        raise rj.Refused("mjs run failed: coordinator busy")
    monkeypatch.setattr(rj, "submit", refuse)
    mjs_stub(monkeypatch, {"J1": first} if first else {}, listing=[("J1", key)] if first else None)
    assert rj.main([str(lane["report"]), "--brief", str(lane["brief"]), "--tree", str(lane["tree"])]) == 2
    assert folder.is_dir() == kept


def test_failed_first_submit_reads_the_key_back(lane, monkeypatch, tmp_path):
    """A fresh folder whose submit failed may still have reached MJS: no job under the key removes it, a live one keeps it."""
    monkeypatch.chdir(lane["tree"])
    monkeypatch.setattr(rj, "STAGE_ROOT", tmp_path / "stage")
    monkeypatch.setattr(rj, "publish", lambda _job: "localhost/mml-job:test")
    key = rj.plan(Args(lane))[2]

    def refuse(*_a):
        raise rj.Refused("mjs run printed no job id")
    monkeypatch.setattr(rj, "submit", refuse)
    mjs_stub(monkeypatch, {"J1": "running"}, listing=[("J1", key)])
    assert rj.main([str(lane["report"]), "--brief", str(lane["brief"]), "--tree", str(lane["tree"])]) == 2
    assert (tmp_path / "stage" / key).is_dir()
    mjs_stub(monkeypatch, {}, listing=[])
    assert rj.main([str(lane["report"]), "--brief", str(lane["brief"]), "--tree", str(lane["tree"])]) == 2
    assert not (tmp_path / "stage" / key).exists()


def test_submit_is_a_plain_image_job(monkeypatch, tmp_path):
    seen = []
    monkeypatch.setattr(rj.subprocess, "run", lambda args, **k: seen.append(args) or subprocess.CompletedProcess(args, 0, stdout="J9\n"))
    assert rj.submit(tmp_path / "reportlint-k", "k", "img", "n") == "J9"
    argv = seen[0]
    assert "--portable" not in argv and "--home-only" not in argv
    assert argv[argv.index("--image") + 1] == "img"
    assert argv[argv.index("--input") + 1] == str(tmp_path / "reportlint-k")


# --- m7-lintverdict1: a lint verdict is not a job failure (MJS reruns a farm job that exits non-zero at home, behind the disc jobs:
# 12-12 261212-082735-c497c2 and 261212-091119-b8aee9 each waited 1-1.5 h for the same answer) ---

def fake_linter(tmp_path, body):
    script = tmp_path / "fake-reportlint.py"
    script.write_text("import sys\n" + body + "\n")
    return script


@pytest.mark.parametrize("code", [0, 1])
def test_lint_verdict_exits_the_job_0(lane, monkeypatch, tmp_path, capfd, code):
    """The lint ran and gave its verdict (0 or 1): the job exits 0; the verdict travels only on `reportlint-job: exit=N`, and the
    host helper reads it back from there."""
    script = fake_linter(tmp_path, f"print('reportlint: [X9] a finding' if {code} else 'reportlint: 0 findings')\nsys.exit({code})")
    outcome = []
    staged_vs_local(lane, monkeypatch, tmp_path, capfd, compare=False, script=script, outcome=outcome)
    rc, verdict, out = outcome[0]
    assert (rc, verdict) == (0, code)
    monkeypatch.setattr(rj.subprocess, "run", lambda *a, **k: subprocess.CompletedProcess(a, 0, stdout="mjs: x\n" + out))
    assert rj.result("J")[1] == code


@pytest.mark.parametrize("body", ["raise RuntimeError('reportlint crashed')", "sys.exit(2)", "import os; os.kill(os.getpid(), 9)"])
def test_linter_crash_or_usage_error_fails_the_job(lane, monkeypatch, tmp_path, capfd, body):
    """No verdict (a traceback, reportlint's exit 2 for an unreadable input or bad arguments, a signal): the job exits non-zero,
    so MJS's home rerun still covers it; the exit line still names the code."""
    outcome = []
    staged_vs_local(lane, monkeypatch, tmp_path, capfd, compare=False, script=fake_linter(tmp_path, body), outcome=outcome)
    rc, verdict, out = outcome[0]
    assert rc != 0 and verdict != 0
    assert "reportlint-job: no verdict" in out


def test_entry_crash_fails_the_job(tmp_path):
    """The entry itself fails before the lint runs (here: no job.json): a non-zero process exit, no exit line."""
    (tmp_path / "stage").mkdir()
    r = subprocess.run([sys.executable, str(ROOT / "tools/mjs/reportlint_entry.py"), str(tmp_path / "stage")],
                       capture_output=True, text=True)
    assert r.returncode != 0 and "reportlint-job: exit=" not in r.stdout


@pytest.mark.parametrize("log, want", [
    ("reportlint-job: begin\nreportlint: [X9] a finding\nreportlint-job: exit=1\n", 1),
    ("reportlint-job: begin\nreportlint: 0 findings\nreportlint-job: exit=0\n", 0),
    ("clone done\n", 2),                                     # done, but no exit line: a job failure, never a pass
    ("reportlint-job: begin\nreportlint: 0 findings\n", 2),  # cut before the exit line
])
def test_wait_takes_the_verdict_from_the_exit_line_not_the_job_state(lane, monkeypatch, tmp_path, capsys, log, want):
    """--wait: every job here ends `done` (exit 0, the new entry's exit for a verdict); the helper's exit is the exit line's N,
    and a done job with no exit line is 2 (job failure), not 0."""
    monkeypatch.chdir(lane["tree"])
    monkeypatch.setattr(rj, "STAGE_ROOT", tmp_path / "stage")
    monkeypatch.setattr(rj, "publish", lambda job: "img")
    monkeypatch.setattr(rj, "submit", lambda *a: "J1")
    monkeypatch.setattr(rj, "wait", lambda j: 0)
    real = subprocess.run

    def run(args, *a, **k):
        if args[:2] == ["mjs", "logs"]:
            return subprocess.CompletedProcess(args, 0, stdout=log)
        if args[:2] == ["mjs", "status"]:
            return subprocess.CompletedProcess(args, 0, stdout=json.dumps({"id": "J1", "state": "done", "active": False,
                                                                           "exit_code": 0}))
        return real(args, *a, **k)
    monkeypatch.setattr(rj.subprocess, "run", run)
    rc = rj.main([str(lane["report"]), "--brief", str(lane["brief"]), "--tree", str(lane["tree"]), "--wait"])
    assert rc == want
    if want == 2:
        assert "ended before reportlint ran" in capsys.readouterr().err
