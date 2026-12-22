"""tools/orch/cutover.py on invented repositories (m7-cutprep1): preflight refusals, the dry run, the phase order and a whole
run against a local bare `origin` with the default-branch stub. No network, no game data."""
import importlib.util
import json
from pathlib import Path
import shutil
import subprocess
import sys

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
import gitrec  # noqa: E402
spec = importlib.util.spec_from_file_location("cutover", ROOT / "tools/orch/cutover.py")
cutover = importlib.util.module_from_spec(spec)
spec.loader.exec_module(cutover)

SERVBOT = "queue: mml\ngit:\n  base: master\n  commit_tag: {task: 'x', text: 'y'}\n"


def git(repo, *args, **kw):
    return subprocess.run(["git", "-C", str(repo), *args], check=True, capture_output=True, text=True, **kw).stdout.strip()


@pytest.fixture
def world(tmp_path, monkeypatch):
    for k, v in {"GIT_AUTHOR_NAME": "t", "GIT_AUTHOR_EMAIL": "t@example.invalid", "GIT_COMMITTER_NAME": "t",
                 "GIT_COMMITTER_EMAIL": "t@example.invalid", "GIT_CONFIG_GLOBAL": "/dev/null", "GIT_CONFIG_NOSYSTEM": "1"}.items():
        monkeypatch.setenv(k, v)
    monkeypatch.delenv("MML_INTEGRATION_BRANCH", raising=False)
    repo = tmp_path / "repo"
    repo.mkdir()
    git(repo, "init", "-q", "-b", "master")
    (repo / "config").mkdir()
    (repo / "tools").mkdir()
    (repo / "config/branches.yaml").write_text("# the one setting\nintegration: master\nrelease_1_0_tag: null\n")
    (repo / "config/servbot.yaml").write_text(SERVBOT)
    shutil.copy(ROOT / "tools/branches.py", repo / "tools/branches.py")
    shutil.copy(ROOT / "tools/check_hygiene.py", repo / "tools/check_hygiene.py")   # the pre-push preflight runs the repo's own
    (repo / "code.c").write_text("int x;\n")
    git(repo, "add", "-A")
    git(repo, "commit", "-q", "-m", "code")
    git(repo, "tag", "-a", "v1.0-linux", "-m", "1.0 linux")
    git(repo, "tag", "v1.0-windows")
    git(repo, "branch", "mml1-2.0")
    git(repo, "switch", "-q", "--orphan", "mml1-docs-draft")
    git(repo, "rm", "-rq", "--cached", "--ignore-unmatch", ".")      # git 2.4x's switch --orphan already empties the index
    for f in ("code.c", "config", "tools"):
        p = repo / f
        if p.is_dir():
            shutil.rmtree(p)
        elif p.exists():
            p.unlink()
    (repo / "README.md").write_text("docs\n")
    (repo / "LICENSE").write_text("MIT\n")
    git(repo, "add", "README.md", "LICENSE")
    git(repo, "commit", "-q", "-m", "docs draft")
    git(repo, "switch", "-q", "master")
    origin = tmp_path / "origin.git"
    git(tmp_path, "init", "-q", "--bare", "-b", "master", str(origin))
    git(repo, "remote", "add", "origin", str(origin))
    git(repo, "push", "-q", "origin", "master", "v1.0-linux", "v1.0-windows")
    git(repo, "fetch", "-q", "origin")
    lane = tmp_path / "lane6"
    git(repo, "worktree", "add", "-q", "-b", "lane6", str(lane), "master")
    (lane / "lane.txt").write_text("lane work\n")
    git(lane, "add", "lane.txt")
    git(lane, "commit", "-q", "-m", "lane work")
    sb = tmp_path / "servbot.json"
    sb.write_text("[]")
    out = tmp_path / "out"
    out.mkdir()
    return {"repo": repo, "origin": origin, "lane": lane, "servbot": sb, "out": out, "tmp": tmp_path}


def args(w, *phases, execute=True):
    a = [*phases, "--repo", str(w["repo"]), "--old", "master", "--servbot-json", str(w["servbot"]),
         "--backup-dir", str(w["out"] / "copy1"), "--copy2-dir", str(w["out"] / "copy2"), "--gh-stub", str(w["origin"]),
         "--record", str(w["out"] / "record.json")]
    return a + (["--execute"] if execute else [])


def refs(repo):
    return git(repo, "for-each-ref", "--format=%(objectname) %(refname)")


def test_dry_run_changes_nothing(world, capsys):
    before = refs(world["repo"]), refs(world["origin"])
    assert cutover.main(args(world, "--backup", "--local", "--remote", execute=False)) == 0
    assert (refs(world["repo"]), refs(world["origin"])) == before
    out = capsys.readouterr().out
    assert "[backup] RUN preflight worktrees" in out and "[backup] DRY bundle" in out and "[remote] DRY delete origin/master" in out
    assert not (world["out"] / "record.json").exists() and not (world["out"] / "copy1").exists()


def test_preflight_refuses_a_dirty_worktree(world, capsys):
    (world["lane"] / "lane.txt").write_text("uncommitted\n")
    assert cutover.main(args(world, "--backup")) == 1
    assert "not clean: lane.txt" in capsys.readouterr().out
    assert not (world["out"] / "copy1").exists()


def test_preflight_refuses_an_open_merge(world, capsys):
    Path(git(world["lane"], "rev-parse", "--path-format=absolute", "--git-path", "MERGE_HEAD")).write_text(
        git(world["repo"], "rev-parse", "mml1-2.0") + "\n")
    assert cutover.main(args(world, "--backup")) == 1
    assert "MERGE_HEAD present" in capsys.readouterr().out


def test_preflight_refuses_a_running_code_task(world, capsys):
    world["servbot"].write_text(json.dumps([{"id": "mml-x-r1", "role": "code", "state": "parked"},
                                            {"id": "mml-y-r1", "role": "review", "state": "running"},
                                            {"id": "mml-z-r1", "role": "code", "state": "done"}]))
    assert cutover.main(args(world, "--backup")) == 1
    out = capsys.readouterr().out
    assert "mml-x-r1 (parked)" in out and "mml-y-r1" not in out and "mml-z-r1" not in out


def test_preflight_refuses_master_ahead_of_origin(world, capsys):
    (world["repo"] / "code.c").write_text("int y;\n")
    git(world["repo"], "commit", "-qam", "unpushed")
    assert cutover.main(args(world, "--backup")) == 1
    assert "(push or fetch first)" in capsys.readouterr().out


def test_preflight_refuses_a_docs_draft_with_code(world, capsys):
    git(world["repo"], "branch", "-f", "mml1-docs-draft", "master")
    assert cutover.main(args(world, "--backup")) == 1
    assert "code paths ['config/branches.yaml'" in capsys.readouterr().out


def test_preflight_refuses_a_branch_the_pre_push_hook_would_refuse(world, capsys):
    """The rehearsal's find: mml1-2.0 branched before master untracked two .team/ files, so its tip fails the layout rule."""
    side = world["tmp"] / "v2"
    git(world["repo"], "worktree", "add", "-q", str(side), "mml1-2.0")
    (side / ".team").mkdir()
    (side / ".team/x-report.md").write_text("lane file\n")
    git(side, "add", "-f", ".team/x-report.md")
    git(side, "-c", "core.hooksPath=/dev/null", "commit", "-qm", "tracked lane file")
    git(world["repo"], "worktree", "remove", str(side))
    assert cutover.main(args(world, "--backup")) == 1
    out = capsys.readouterr().out
    assert "the pre-push hook would refuse" in out and ".team/x-report.md" in out
    assert not (world["out"] / "copy1").exists()


def test_local_and_remote_refuse_without_a_backup(world, capsys):
    assert cutover.main(args(world, "--local")) == 1
    assert "no passed backup" in capsys.readouterr().err
    assert cutover.main(args(world, "--remote")) == 1
    assert not git(world["repo"], "branch", "--list", "mml1-1.0")


def test_record_inside_a_worktree_is_refused(world):
    a = args(world, "--backup")
    a[a.index("--record") + 1] = str(world["lane"] / "record.json")
    assert cutover.main(a) == 1


def test_force_push_is_refused(world):
    c = cutover.Cutover(cutover.parse(args(world, "--remote")))
    for bad in (["+refs/heads/master:refs/heads/master"], ["--force", "origin", "master"], ["-f", "origin"]):
        with pytest.raises(cutover.StepFailed, match="golden rule 2"):
            c.push(*bad)


def test_whole_run(world, capsys):
    repo, origin = world["repo"], world["origin"]
    old_master = git(repo, "rev-parse", "master")
    assert cutover.main(args(world, "--backup", "--local", "--remote")) == 0, capsys.readouterr()
    rec = json.loads((world["out"] / "record.json").read_text())
    assert all(s["ok"] for s in rec["steps"]) and rec["backup"]["passed"] and rec["local"]["done"] and rec["remote"]["done"]
    b = rec["backup"]
    assert b["checked"]["refs/heads/master"] == old_master and set(b["checked"]) == {
        "refs/heads/master", "refs/heads/mml1-2.0", "refs/tags/v1.0-linux", "refs/tags/v1.0-windows"}
    for copy in (Path(b["dir"]), Path(b["copy2"])):
        bundle = copy / Path(b["bundle"]).name
        assert cutover.sha256(bundle) == b["sha256"] and not (bundle.stat().st_mode & 0o222) and not (copy.stat().st_mode & 0o222)
    # local: mml1-1.0 = old master + the flip; master = a parentless docs commit; the lane is untouched.
    assert git(repo, "rev-parse", "mml1-1.0~1") == old_master
    assert git(repo, "show", "mml1-1.0:config/branches.yaml").splitlines()[1] == "integration: mml1-1.0"
    assert "  base: mml1-1.0" in git(repo, "show", "mml1-1.0:config/servbot.yaml")
    assert git(repo, "symbolic-ref", "--short", "HEAD") == "mml1-1.0"
    docs = git(repo, "rev-parse", "master")
    assert git(repo, "rev-list", "--parents", "-n1", "master") == docs           # no parent
    assert git(repo, "ls-tree", "--name-only", "master").split() == ["LICENSE", "README.md"]
    assert subprocess.run(["git", "-C", str(repo), "merge-base", "master", "mml1-1.0"], capture_output=True).returncode == 1
    assert rec["local"]["lanes"][0]["branch"] == "lane6" and rec["local"]["lanes"][0]["merge_base"] == old_master
    # remote: the three branches, master = the docs commit, default back on master, no force needed.
    heads = {ref: oid for oid, ref in gitrec.remote_refs(git(repo, "ls-remote", "--heads", str(origin)) + "\n")}
    assert heads == {"refs/heads/master": docs, "refs/heads/mml1-1.0": git(repo, "rev-parse", "mml1-1.0"),
                     "refs/heads/mml1-2.0": git(repo, "rev-parse", "mml1-2.0")}
    assert git(origin, "symbolic-ref", "--short", "HEAD") == "master"
    # a second run of every phase changes nothing more (each step sees it done)
    remote_before = refs(origin)
    assert cutover.main(args(world, "--local", "--remote")) == 0
    assert refs(origin) == remote_before and git(repo, "rev-parse", "master") == docs


def test_remote_refuses_when_origin_master_moved(world, capsys):
    assert cutover.main(args(world, "--backup", "--local")) == 0
    other = world["tmp"] / "other"
    git(world["tmp"], "clone", "-q", str(world["origin"]), str(other))
    (other / "code.c").write_text("int late;\n")
    git(other, "commit", "-qam", "late push")
    git(other, "push", "-q", "origin", "master")
    assert cutover.main(args(world, "--remote")) == 1
    assert "not the backed-up" in capsys.readouterr().out
    assert "mml1-1.0" not in git(world["repo"], "ls-remote", "--heads", str(world["origin"]))


@pytest.mark.parametrize("move", ["master", "mml1-1.0"])
def test_remote_refuses_when_a_local_ref_moved_after_local(world, capsys, move):
    """cutprep1 review P2 #1: a local master moved back to the code tip (or mml1-1.0 moved off the flip) between --local and
    --remote must stop the run before any push, remote delete or default-branch change."""
    repo, origin = world["repo"], world["origin"]
    code_tip = git(repo, "rev-parse", "master")
    assert cutover.main(args(world, "--backup", "--local")) == 0, capsys.readouterr()
    if move == "master":
        git(repo, "update-ref", "refs/heads/master", code_tip)          # every worktree stays clean
    else:
        (repo / "code.c").write_text("int after_flip;\n")             # repo is the integration checkout, now on mml1-1.0
        git(repo, "commit", "-qam", "after the flip")
    remote_before, default_before = refs(origin), git(origin, "symbolic-ref", "HEAD")
    capsys.readouterr()
    assert cutover.main(args(world, "--remote")) == 1
    out = capsys.readouterr().out
    assert f"local {move} is" in out and "nothing pushed" in out
    assert refs(origin) == remote_before and git(origin, "symbolic-ref", "HEAD") == default_before
    assert "] RUN push" not in out and "] RUN delete" not in out and "] RUN default" not in out
    rec = json.loads((world["out"] / "record.json").read_text())
    assert "remote" not in rec and rec["steps"][-1]["step"] == "local refs equal the record" and not rec["steps"][-1]["ok"]


def test_record_parent_is_created(world, capsys):
    """cutprep1 review P2 #2: the documented first run names a record whose folder does not exist yet."""
    rec = world["tmp"] / "fresh" / "deeper" / "cutover-record.json"
    a = args(world, "--backup", execute=False)
    a[a.index("--record") + 1] = str(rec)
    assert cutover.main(a) == 0, capsys.readouterr()
    assert not rec.parent.exists()                                      # a dry run changes nothing
    assert cutover.main(a + ["--execute"]) == 0, capsys.readouterr()
    r = json.loads(rec.read_text())
    assert r["backup"]["passed"] and r["steps"][0]["step"] == "preflight worktrees"


def test_record_write_error_stops_cleanly(world, capsys):
    blocker = world["tmp"] / "afile"
    blocker.write_text("not a folder\n")
    a = args(world, "--backup")
    a[a.index("--record") + 1] = str(blocker / "record.json")
    assert cutover.main(a) == 1
    err = capsys.readouterr().err
    assert "cutover: STOPPED: cannot create the record folder" in err and "Traceback" not in err
    assert not (world["out"] / "copy1").exists()
