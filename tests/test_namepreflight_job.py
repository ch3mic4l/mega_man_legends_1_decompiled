"""tools/mjs/namepreflight_job.py: namepreflight --evidence as an MJS job (m7-retrotool21), on throwaway repositories and a
throwaway share (no game data, no MJS, no Servbot)."""
import json
import os
import re
from pathlib import Path
import subprocess
import sys
from types import SimpleNamespace

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path[:0] = [str(ROOT / "tools/mjs"), str(ROOT / "tools")]
import namepreflight  # noqa: E402
import namepreflight_entry as entry  # noqa: E402
import namepreflight_job as nj  # noqa: E402
import reportlint_job as shared  # noqa: E402
import run as mjsrun  # noqa: E402

FILE = "src/ovl/st05/talk_npcs.c"
HEAD = "# Claims\n\n| lane | scope | state |\n|---|---|---|\n"


def git(repo, *args):
    return subprocess.run(["git", "-C", str(repo), "-c", "user.name=t", "-c", "user.email=t@example.invalid", *args],
                          check=True, capture_output=True, text=True).stdout.strip()


def write(repo, path, text):
    p = Path(repo) / path
    p.parent.mkdir(parents=True, exist_ok=True)
    p.write_text(text)


@pytest.fixture
def lane(tmp_path, monkeypatch):
    """A main tree on master, a lane worktree `swfix` that renames a function in a file another lane claimed, an `.team/`
    review report naming the claiming task's reviewed range, a Servbot snapshot and a throwaway share."""
    main = tmp_path / "MML1"
    main.mkdir()
    git(main, "init", "-q", "-b", "master")
    write(main, "config/symbols.us.main.txt", "Boot_start = 0x800133D8; // type:func\n")
    write(main, FILE, "void f(void) {\n    func_80031734();\n}\n")
    write(main, "src/main/pool_bearing.c", "INCLUDE_ASM(\"x\", func_80031734);\nint g = 1;\n")
    write(main, "docs/claims.md", HEAD + f"| farmhits | m7-stgsingle1 r1: {FILE} | LIVE |\n")
    git(main, "add", "-A")
    git(main, "commit", "-qm", "base")
    base = git(main, "rev-parse", "HEAD")
    tree = tmp_path / "MML1-swfix"
    git(main, "worktree", "add", "-q", "-b", "swfix", str(tree))
    write(tree, "config/symbols.us.main.txt", "Boot_start = 0x800133D8; // type:func\nPool_take_object = 0x80031734; // type:func\n")
    for path in (FILE, "src/main/pool_bearing.c"):
        p = tree / path
        p.write_text(p.read_text().replace("func_80031734", "Pool_take_object"))
    git(tree, "commit", "-qam", "[sym] rename")
    tip = git(tree, "rev-parse", "HEAD")
    team = main / ".team"
    team.mkdir()
    report = team / "m7-stgsingle1-r1-review.md"
    report.write_text(f"# review\n\nReviewed `{base}..{base}`\n\nVERDICT: CHANGES REQUESTED\n")
    tasks = [{"id": "mml-m7-stgsingle1-r1", "state": "done", "lane": "farmhits", "created": 1.0e9, "started": 1.0e9},
             {"id": "mml-m7-stgsingle1-r1-review", "of": "mml-m7-stgsingle1-r1", "state": "done", "created": 1.1e9,
              "report": str(report), "note": "VERDICT: CHANGES REQUESTED\n"}]
    tips = [{"id": "farmhits-tip1", "state": "merged", "tasks": ["mml-m7-stgsingle1-r1"], "rev": base}]
    share = tmp_path / "share"
    monkeypatch.setattr(mjsrun, "SHARE", share)
    monkeypatch.setattr(mjsrun, "image_tag", lambda: "localhost/mml-job:test")
    monkeypatch.setattr(entry, "MIRROR", "file://" + str(share / "mml.git"))
    monkeypatch.setattr(entry, "tool_script", lambda _tool: ROOT / "tools/namepreflight.py")
    monkeypatch.setattr(nj, "TOOL_REPO", tree)       # the tool revision is pushed from the fixture, run from this checkout
    monkeypatch.setattr(nj, "STAGE_ROOT", tmp_path / "staging")
    monkeypatch.setattr(namepreflight, "servbot_tasks", lambda: pytest.fail("live tasks read"))
    monkeypatch.setattr(namepreflight, "servbot_tips", lambda: pytest.fail("live tips read"))
    monkeypatch.delenv("SERVBOT_TASK", raising=False)
    monkeypatch.delenv("MJS_JOB_ID", raising=False)
    monkeypatch.delenv("MJS_NODE", raising=False)
    monkeypatch.setenv("TMPDIR", str(tmp_path / "jobtmp"))
    (tmp_path / "jobtmp").mkdir()
    return SimpleNamespace(main=main, tree=tree, base=base, tip=tip, report=report, tasks=tasks, tips=tips, share=share,
                           tmp=tmp_path)


def args(lane, **kw):
    a = dict(range=f"{lane.base}..{lane.tip}", tree=str(lane.tree), master=None, lane=None, task=None, rule="23", late=None,
             base=None, servbot_state=None, tool=None)
    a.update(kw)
    return SimpleNamespace(**a)


def run_job(lane, capfd, a=None, snapshot=None):
    """Plan, stage and publish as the helper does, then run the entry as the job would, in-process. -> (exit, output lines)."""
    a = a or args(lane)
    snap = snapshot if snapshot is not None else {"tasks": json.loads(json.dumps(lane.tasks)), "tips": lane.tips}
    job, inputs, blob, key = nj.plan(a, snapshot=snap)
    folder, _fresh = nj.stage(job, inputs, blob, key)
    nj.publish(job)
    capfd.readouterr()
    code = entry.main(folder)
    out = capfd.readouterr().out.splitlines()
    begin = out.index(nj.BEGIN)
    end = next(i for i, x in enumerate(out) if x.startswith(nj.EXIT))
    assert int(out[end][len(nj.EXIT):]) == code
    return code, job, out[begin + 1:end]


def local(lane, capfd, monkeypatch, tasks, tips):
    """The pane run: namepreflight --evidence on the lane tree with live Servbot (faked)."""
    monkeypatch.setattr(namepreflight, "servbot_tasks", lambda: tasks)
    monkeypatch.setattr(namepreflight, "servbot_tips", lambda: tips)
    capfd.readouterr()
    code = namepreflight.main([f"{lane.base}..{lane.tip}", "--evidence", "--master", "master", "--rule", "23",
                               "--lane", "swfix", "--repo", str(lane.tree)])
    out = capfd.readouterr().out.splitlines()
    monkeypatch.setattr(namepreflight, "servbot_tasks", lambda: pytest.fail("live tasks read"))
    monkeypatch.setattr(namepreflight, "servbot_tips", lambda: pytest.fail("live tips read"))
    return code, [same_verdicts(x) for x in out]


SERVBOT_SOURCE = re.compile(r"Servbot: (?:live|SNAPSHOT, not live) \((?:[^()]|\([^()]*\))*\)")


def same_verdicts(text):
    """TEXT with the heading's Servbot-source clause (m7-evidsnap1: live or the snapshot's files and capture time) made generic,
    so a snapshot run can be compared with a live run of the same moment."""
    return SERVBOT_SOURCE.sub("Servbot: <source>", text)


def body(lines):
    """The job output without its header: namepreflight's own lines."""
    rest = [x for x in lines if not x.startswith(("namepreflight-job: master ", "lane refs: ", "servbot snapshot: ",
                                                   "  not staged: "))]
    return [same_verdicts(x) for x in rest]


def test_a_clone_without_master_gets_the_ref_from_the_helper(lane, capfd):
    """The job's clone starts empty (no `master`: `master: not a commit` before this helper); the entry gives it master at the
    published sha, and namepreflight runs to its verdicts."""
    code, job, out = run_job(lane, capfd)
    assert code in (0, 1), out
    assert not any("not a commit" in x for x in out), out
    assert out[0].startswith(f"namepreflight-job: master {lane.base} ")
    assert any(x.startswith("## namepreflight") or x.startswith("| `") for x in out), out


def test_the_header_names_master_and_the_lane_refs(lane, capfd):
    _code, job, out = run_job(lane, capfd)
    (refs,) = [x for x in out if x.startswith("lane refs: ")]
    assert f"master {lane.base[:10]}" in refs and f"swfix {lane.tip[:10]}" in refs, refs
    (snap,) = [x for x in out if x.startswith("servbot snapshot: ")]
    assert "2 tasks, 1 tips" in snap and "review reports staged 1, not staged 0" in snap, snap


@pytest.mark.parametrize("with_tips", [True, False])
def test_the_staged_snapshot_gives_the_live_verdicts(lane, capfd, monkeypatch, with_tips):
    """The same claim rows, verdicts and citations as a pane run with live Servbot on the same fixture; the review's report
    (read for its reviewed range) is read from its staged copy."""
    tips = lane.tips if with_tips else []
    lcode, lout = local(lane, capfd, monkeypatch, lane.tasks, tips)
    code, _job, out = run_job(lane, capfd, snapshot={"tasks": json.loads(json.dumps(lane.tasks)), "tips": tips})
    assert (code, body(out)) == (lcode, lout)


def test_an_unstaged_report_reads_as_none_and_is_counted(lane, capfd, monkeypatch):
    """A review report the guard refuses (here: not under a .team/ folder) is not staged; the job reads no report there, the
    header counts it, and the verdicts equal a live run whose report is missing."""
    outside = lane.tmp / "elsewhere" / "review.md"
    outside.parent.mkdir()
    outside.write_text(lane.report.read_text())
    tasks = json.loads(json.dumps(lane.tasks))
    tasks[1]["report"] = str(outside)
    code, _job, out = run_job(lane, capfd, snapshot={"tasks": tasks, "tips": lane.tips})
    (snap,) = [x for x in out if x.startswith("servbot snapshot: ")]
    assert "not staged 1" in snap and any(x.startswith(f"  not staged: {outside}") for x in out), out
    gone = json.loads(json.dumps(lane.tasks))
    gone[1]["report"] = str(lane.tmp / "missing.md")
    lcode, lout = local(lane, capfd, monkeypatch, gone, lane.tips)
    assert (code, body(out)) == (lcode, lout)


def test_master_is_the_commit_the_caller_names(lane, capfd):
    """--master SHA: the job's `master` is that commit, not the local branch."""
    git(lane.main, "commit", "-q", "--allow-empty", "-m", "later master")
    _code, job, out = run_job(lane, capfd, a=args(lane, master=lane.base))
    assert job["master_rev"] == lane.base and job["heads"]["master"] == lane.base
    assert out[0].startswith(f"namepreflight-job: master {lane.base} ")


def test_the_job_never_reads_servbot(lane, capfd, monkeypatch):
    """Inside the job no live Servbot exists: the entry passes --servbot-state (the fixture's fakes fail on any live read)."""
    code, job, out = run_job(lane, capfd)
    assert "--servbot-state" not in job["argv"]          # added by the entry, pointing at the staged snapshot
    assert not any("Servbot cannot be read" in x for x in out), out


def test_the_key_follows_the_snapshot(lane):
    a = args(lane)
    snap = lambda: {"tasks": json.loads(json.dumps(lane.tasks)), "tips": lane.tips}  # noqa: E731
    k1 = nj.plan(a, snapshot=snap())[3]
    assert nj.plan(a, snapshot={**snap(), "taken": "2026-12-04T00:00:00Z"})[3] == k1      # the time is not in the key
    other = snap()
    other["tasks"][0]["state"] = "running"
    assert nj.plan(a, snapshot=other)[3] != k1


def test_dry_run_prints_the_refs_and_submits_nothing(lane, monkeypatch, capsys):
    monkeypatch.setattr(nj, "snapshot_now", lambda: {"tasks": lane.tasks, "tips": lane.tips})
    monkeypatch.setattr(nj, "submit", lambda *a: pytest.fail("submitted"))
    monkeypatch.setattr(nj, "publish", lambda *a: pytest.fail("published"))
    assert nj.main([f"{lane.base}..{lane.tip}", "--tree", str(lane.tree), "--dry-run"]) == 0
    out = capsys.readouterr().out
    assert f"master={lane.base}" in out and f"swfix {lane.tip[:10]}" in out, out


def test_inside_a_job_the_helper_refuses(lane, monkeypatch, capsys):
    monkeypatch.setenv("MJS_JOB_ID", "x")
    monkeypatch.setattr(nj, "submit", lambda *a: pytest.fail("submitted"))
    assert nj.main([f"{lane.base}..{lane.tip}", "--tree", str(lane.tree)]) == 2


def test_result_reads_the_markers(monkeypatch):
    log = "noise\nnamepreflight-job: begin\nnamepreflight-job: master abc\n| row |\nnamepreflight-job: exit=1\ntrailer\n"
    monkeypatch.setattr(nj.subprocess, "run", lambda *a, **k: SimpleNamespace(stdout=log, returncode=0))
    assert nj.result("J") == (["namepreflight-job: master abc", "| row |"], 1)
    monkeypatch.setattr(nj.subprocess, "run", lambda *a, **k: SimpleNamespace(stdout="boom\n", returncode=0))
    assert nj.result("J")[1] is None


def test_submit_is_a_plain_image_job(monkeypatch, tmp_path):
    seen = []
    monkeypatch.setattr(nj.subprocess, "run", lambda argv, **k: seen.append(argv) or SimpleNamespace(stdout="J1\n",
                                                                                                   returncode=0, stderr=""))
    assert nj.submit(tmp_path / "namepreflight-k", "k", "img:tag", "mml-namepreflight-swfix") == "J1"
    (argv,) = seen
    assert "--image" in argv and "--input" in argv and argv[argv.index("--key") + 1] == "mml-namepreflight-k"
    assert "--home-only" not in argv and "--portable" not in argv and not any("entry.sh" in x for x in argv)
    assert all(x in argv for x in ("-c", "-m", "-t"))


def test_only_guarded_team_text_is_staged(lane, capfd):
    """Only guarded `.team/` text is staged: the staging folder holds the review report and nothing outside .team."""
    job, inputs, blob, key = nj.plan(args(lane), snapshot={"tasks": lane.tasks, "tips": lane.tips})
    folder, _ = nj.stage(job, inputs, blob, key)
    staged = sorted(str(p.relative_to(folder / "files")) for p in (folder / "files").rglob("*") if p.is_file())
    assert staged == [str(lane.report)[1:]]
    assert json.loads((folder / "servbot.json").read_text())["tips"] == lane.tips
    assert (folder / "entry.py").read_text() == (ROOT / "tools/mjs/namepreflight_entry.py").read_text()
    assert os.path.isfile(folder / "job.json")


def symlinked(lane, reviewed):
    """A lane `.team/` symlink to the shared report (rewritten to review REVIEWED): the snapshot names the link."""
    lane.report.write_text(f"# review\n\nReviewed `{lane.base}..{reviewed}`\n\nVERDICT: CHANGES REQUESTED\n")
    link_dir = lane.tree / ".team"
    link_dir.mkdir(exist_ok=True)
    link = link_dir / lane.report.name
    link.symlink_to(lane.report)
    tasks = json.loads(json.dumps(lane.tasks))
    tasks[1]["report"] = str(link)
    return link, tasks


def run_job_without_link(lane, capfd, link, snapshot):
    """run_job, but the host symlink is gone before the entry runs, as it is on the job's host."""
    job, inputs, blob, key = nj.plan(args(lane), snapshot=snapshot)
    folder, _fresh = nj.stage(job, inputs, blob, key)
    nj.publish(job)
    link.unlink()
    try:
        capfd.readouterr()
        code = entry.main(folder)
    finally:
        link.symlink_to(lane.report)
    out = capfd.readouterr().out.splitlines()
    begin = out.index(nj.BEGIN)
    end = next(i for i, x in enumerate(out) if x.startswith(nj.EXIT))
    return code, job, out[begin + 1:end]


@pytest.mark.parametrize("reviewed", ["base", "tip"])
def test_a_symlinked_report_is_staged_through_the_host_map(lane, capfd, monkeypatch, reviewed):
    """retrotool21 review P2: a guarded report reached through a symlink is staged under its canonical path; the job (no host
    link) reads it through the host's map, so the verdicts equal a live run. With `tip` the report's reviewed revision is off
    master, which refuses the merged-tip landing the snapshot also offers (review_landing): losing the report would turn the
    live CHANGES claim historical."""
    link, tasks = symlinked(lane, lane.base if reviewed == "base" else lane.tip)
    lcode, lout = local(lane, capfd, monkeypatch, tasks, lane.tips)
    code, job, out = run_job_without_link(lane, capfd, link, {"tasks": json.loads(json.dumps(tasks)), "tips": lane.tips})
    assert job["report_map"] == {str(link): str(lane.report)[1:]}
    (snap,) = [x for x in out if x.startswith("servbot snapshot: ")]
    assert "review reports staged 1, not staged 0" in snap, snap
    assert (code, body(out)) == (lcode, lout)
    if reviewed == "tip":
        assert any(f"{lane.tip[:10]}" in x and "not on master" in x for x in lout), lout
        # the fallback the report blocks: without it, the merged tip is a landing and the verdicts differ
        gone = json.loads(json.dumps(tasks))
        gone[1]["report"] = ""
        gone[1]["note"] = "VERDICT: CHANGES REQUESTED\n"
        _c, fout = local(lane, capfd, monkeypatch, gone, lane.tips)
        assert fout != lout


def test_a_mapped_report_without_its_copy_is_counted_not_dropped(lane, capfd):
    """A report the host mapped whose staged copy is absent in the job reads as none AND is counted as not staged."""
    link, tasks = symlinked(lane, lane.tip)
    job, inputs, blob, key = nj.plan(args(lane), snapshot={"tasks": tasks, "tips": lane.tips})
    folder, _ = nj.stage(job, inputs, blob, key)
    nj.publish(job)
    (folder / "files" / str(lane.report)[1:]).unlink()
    capfd.readouterr()
    entry.main(folder)
    out = capfd.readouterr().out.splitlines()
    (snap,) = [x for x in out if x.startswith("servbot snapshot: ")]
    assert "not staged 1" in snap and any(x.startswith(f"  not staged: {link}: mapped to") for x in out), out


def test_plan_key_follows_the_publish_form(lane, monkeypatch):
    """m7-mirrorpush1: the publish form is in job.json and the key (no ref or job shared with the older form)."""
    snap = lambda: {"tasks": json.loads(json.dumps(lane.tasks)), "tips": lane.tips}  # noqa: E731
    job, _inputs, _blob, key = nj.plan(args(lane), snapshot=snap())
    assert job["publish"] == nj.shared.PUBLISH_FORMAT and job["ref"].endswith(key)
    monkeypatch.setattr(nj.shared, "PUBLISH_FORMAT", 3)
    assert nj.plan(args(lane), snapshot=snap())[3] != key
