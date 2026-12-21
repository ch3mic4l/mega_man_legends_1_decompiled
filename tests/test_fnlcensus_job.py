"""Git-only census submission: guarded inputs, pinned refs and an isolated entry.

Historical holds fixture below is normalized from backlogplan4's Step 1 and
Method (no original queue notes, commands, paths or credentials). Live states
are represented by queued; brief assignments retain the report's task/F-ids.
"""
import json
from pathlib import Path
import subprocess
import sys

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path[:0] = [str(ROOT / "tools/mjs"), str(ROOT / "tools")]
import fnlcensus_job as job  # noqa: E402
import fnlcensus  # noqa: E402


def git(tree, *args):
    return subprocess.check_output(["git", "-C", str(tree), "-c", "user.name=t", "-c", "user.email=t@t", *args],
                                   text=True).strip()


@pytest.fixture
def repo(tmp_path, monkeypatch):
    tree = tmp_path / "repo"
    tree.mkdir()
    git(tree, "init", "-q", "-b", "master")
    (tree / "a.txt").write_text("synthetic\n")
    git(tree, "add", ".")
    git(tree, "commit", "-qm", "base")
    team = tmp_path / ".team"
    team.mkdir()
    brief = team / "m7-synthetic-r1-task.md"
    brief.write_text("# Task m7-synthetic\n## Rows\n- F101\n")
    tasks = team / "snapshot.txt"
    tasks.write_text(json.dumps([{"id": "mml-m7-synthetic-r1", "state": "queued", "role": "code",
                                  "brief": str(brief), "note": "omit private queue notes"}]))
    monkeypatch.setattr(job, "STAGE_ROOT", tmp_path / "staging")
    return tree, brief, tasks


def test_plan_stage_key_and_snapshot(repo):
    tree, brief, tasks = repo
    spec, inputs, key = job.plan(tree, tasks_file=tasks)
    assert "note" not in spec["tasks"][0]
    assert spec["ref"] == "refs/mjs/fnlcensus-" + key
    folder, fresh = job.stage(spec, inputs, key)
    assert fresh
    assert (folder / "files" / str(brief)[1:]).read_text() == brief.read_text()
    assert "import reportlint_job" not in (folder / "entry.py").read_text()
    assert job.stage(spec, inputs, key) == (folder, False)
    assert job.plan(tree, tasks_file=tasks)[2] == key
    brief.write_text(brief.read_text() + "- F062\n")
    assert job.plan(tree, tasks_file=tasks)[2] != key


@pytest.mark.parametrize("bad", ["missing", "symlink", "binary", "disc"])
def test_refuses_bad_briefs(repo, bad):
    tree, brief, tasks = repo
    if bad == "missing":
        brief.unlink()
    elif bad == "symlink":
        target = brief.with_name("target.md")
        brief.rename(target)
        brief.symlink_to(target)
    elif bad == "binary":
        brief.write_bytes(b"bad\0text")
    else:
        dest = brief.parent / "disks" / brief.name
        dest.parent.mkdir()
        brief.rename(dest)
        data = json.loads(tasks.read_text())
        data[0]["brief"] = str(dest)
        tasks.write_text(json.dumps(data))
    with pytest.raises(job.shared.Refused):
        job.plan(tree, tasks_file=tasks)


def test_input_change_after_plan_is_refused(repo):
    tree, brief, tasks = repo
    spec, inputs, key = job.plan(tree, tasks_file=tasks)
    brief.write_text("changed\n")
    with pytest.raises(job.shared.Refused, match="changed while staging"):
        job.stage(spec, inputs, key)


def test_submit_plain_image_with_explicit_resources(repo, monkeypatch):
    tree, _, tasks = repo
    spec, inputs, key = job.plan(tree, tasks_file=tasks)
    folder, _ = job.stage(spec, inputs, key)
    commands = []

    def run(args, **kwargs):
        commands.append(args)
        return subprocess.CompletedProcess(args, 0, "job-id\n", "")

    monkeypatch.setattr(job.subprocess, "run", run)
    assert job.submit(folder, key, "image") == "job-id"
    args = commands[0]
    assert args[:2] == ["mjs", "run"]
    for flag, value in [("-c", "1"), ("-m", "2G"), ("-t", "30m"), ("--key", "mml-fnlcensus-" + key),
                        ("--input", str(folder)), ("--image", "image")]:
        assert args[args.index(flag) + 1] == value
    assert not {"--portable", "--home-only", "--when"} & set(args)
    assert "/opt/mml/entry.sh" not in " ".join(args)


@pytest.mark.parametrize("refused", ["scratch-wip", "lane8"])
def test_submit_with_refused_branch(repo, monkeypatch, capsys, refused):
    tree, _, tasks = repo
    git(tree, "worktree", "add", "-qb", "scratch-wip", str(tree.parent / "scratch"))
    git(tree.parent / "scratch", "commit", "--allow-empty", "-qm", "scratch work")
    git(tree, "branch", "lane8", "scratch-wip")  # fixed lane without a worktree
    mirror = tree.parent / "mirror"
    git(tree, "init", "-q", "--bare", str(mirror))
    monkeypatch.setattr(job, "MIRROR", str(mirror))
    submitted = []

    def publish(spec):
        assert set(spec["heads"]) == {"master", "lane8"}
        assert "scratch-wip" not in spec["excluded"]
        for name, sha in spec["heads"].items():
            if name != refused:
                git(tree, "push", "-q", str(mirror), f"{sha}:{spec['ref']}/heads/{name}")
        return "test-image"

    monkeypatch.setattr(job.shared, "publish", publish)
    monkeypatch.setattr(job, "submit", lambda *args: submitted.append(args) or "test-id")
    monkeypatch.setattr(job, "require_caller", lambda _: None)
    result = job.main(["--tree", str(tree), "--tasks", str(tasks)])
    err = capsys.readouterr().err
    assert "note: skipping worktree branch scratch-wip" in err
    if refused == "scratch-wip":
        assert result == 0 and len(submitted) == 1
    else:
        assert result == 2 and not submitted
        assert "lane lane8 was refused or moved" in err


def test_queue_lane_resolves_through_worktree(repo, capsys):
    """A task whose lane names no branch (queue lane1) plans the branch its worktree has checked out (review
    censusjob2 finding 1); a scratch worktree no task names still gets the skip note."""
    tree, _, tasks = repo
    git(tree, "worktree", "add", "-qb", "rel10wip", str(tree.parent / "relwt"))
    git(tree.parent / "relwt", "commit", "--allow-empty", "-qm", "release work")
    git(tree, "worktree", "add", "-qb", "scratch-wip", str(tree.parent / "scratch"))
    git(tree.parent / "scratch", "commit", "--allow-empty", "-qm", "scratch work")
    task = json.loads(tasks.read_text())[0]
    tasks.write_text(json.dumps([dict(task, lane="lane1", worktree=str(tree.parent / "relwt"))]))
    spec, _, _ = job.plan(tree, tasks_file=tasks)
    err = capsys.readouterr().err
    assert spec["heads"]["rel10wip"] == git(tree, "rev-parse", "rel10wip")
    assert "scratch-wip" not in spec["heads"]
    assert spec["tasks"][0]["run_lane"] == "rel10wip" and "worktree" not in spec["tasks"][0]
    assert "skipping worktree branch rel10wip" not in err
    assert "note: skipping worktree branch scratch-wip outside the census lane list" in err
    assert "has no local branch" not in err


def test_unresolved_task_lane_is_noted(repo, capsys):
    """A task-named lane that is no branch and that no worktree resolves is named (review censusjob2 finding 2);
    a task with one resolvable name, or the integration branch, is not."""
    tree, _, tasks = repo
    git(tree, "checkout", "-q", "--detach")
    task = json.loads(tasks.read_text())[0]
    tasks.write_text(json.dumps([
        dict(task, id="mml-m7-typo-r1", run_lane="lane8-typo"),
        dict(task, id="mml-m7-detached-r1", lane="lane1", worktree=str(tree)),
        dict(task, id="mml-m7-gone-r1", lane="lane2", worktree=str(tree.parent / "gone")),
        dict(task, id="mml-m7-ok-r1", lane="lane3", run_lane="master")]))
    spec, _, _ = job.plan(tree, tasks_file=tasks)
    err = capsys.readouterr().err
    for name in ("lane8-typo", "lane1", "lane2"):
        assert f"fnlcensus-job: note: planned lane {name} has no local branch" in err
    assert "planned lane lane3" not in err and "planned lane master" not in err
    assert set(spec["heads"]) == {"master"}
    assert all("run_lane" not in t or t["run_lane"] in ("lane8-typo", "master") for t in spec["tasks"])


def test_merged_lane_excluded_before_publication(repo, monkeypatch):
    tree, _, tasks = repo
    sha = git(tree, "rev-parse", "master")
    git(tree, "checkout", "-qb", "relpath")
    tasks.write_text(json.dumps([dict(json.loads(tasks.read_text())[0], lane="relpath")]))
    spec, _, _ = job.plan(tree, tasks_file=tasks)
    assert spec["heads"] == {"master": sha}
    assert spec["excluded"] == {"master": sha, "relpath": sha}
    assert spec["integration_tip"] == sha
    published = []
    monkeypatch.setattr(job.shared, "publish", lambda s: published.append(s["heads"].copy()) or "image")
    monkeypatch.setattr(job.subprocess, "check_output", lambda *a, **k:
                        sha + "\t" + spec["ref"] + "/heads/master\n")
    assert job.publish(spec) == "image"
    assert published == [{"master": sha}]


def test_merged_lane_live_claim_reaches_entry(repo, monkeypatch, capfd):
    tree, _, tasks = repo
    monkeypatch.setattr(job, "ROOT", tree)
    (tree / "docs").mkdir()
    (tree / "docs/claims.md").write_text(
        "| lane | scope | state |\n|---|---|---|\n"
        "| merged | task: `src/main/a.c` `One` | live: work remains |\n")
    git(tree, "add", "docs")
    git(tree, "commit", "-qm", "live claim on merged tip")
    git(tree, "checkout", "-qb", "merged")
    tasks.write_text(json.dumps([dict(json.loads(tasks.read_text())[0], run_lane="merged")]))
    spec, inputs, key = job.plan(tree, tasks_file=tasks)
    assert "merged" in spec["excluded"] and "merged" not in spec["heads"]
    folder, _ = job.stage(spec, inputs, key)
    commands = []
    real_run = job.subprocess.run

    def run(args, **kwargs):
        if args[0] == sys.executable:
            commands.append(args)
            return subprocess.CompletedProcess(args, 0)
        return real_run(args, **kwargs)

    monkeypatch.setattr(job.subprocess, "run", run)
    monkeypatch.setattr(job, "MIRROR", str(tree))
    for suffix, sha in [("head", spec["head"]), ("linter", spec["linter"]),
                        ("heads/master", spec["integration_tip"])]:
        git(tree, "update-ref", spec["ref"] + "/" + suffix, sha)
    assert job.entry(folder) == 0
    args = commands[0]
    lanes = args[args.index("--lanes") + 1].split(",")
    pinned = next(x.split("=", 1)[1] for x in lanes if x.startswith("merged="))
    class Matcher:
        def keys_in(self, _text):
            return set()
    holds, _ = fnlcensus.claim_holds("merged", pinned, Matcher(), ["main/a:One"], root=folder / "repo")
    assert holds == {"main/a:One": {"claim:merged"}}
    assert "pinned holds retained" in capfd.readouterr().out


def test_standalone_entry_rewrites_tasks_and_fetches_pinned_lanes(repo, monkeypatch):
    tree, brief, tasks = repo
    git(tree, "checkout", "-qb", "unmerged")
    tasks.write_text(json.dumps([dict(json.loads(tasks.read_text())[0], lane="unmerged")]))
    # Synthetic tool checks the entry's contract without Servbot or host paths.
    (tree / "tools").mkdir()
    (tree / "tools/fnlcensus.py").write_text(
        "import json, pathlib, subprocess, sys\n"
        "a=sys.argv\n"
        "t=json.loads(pathlib.Path(a[a.index('--tasks')+1]).read_text())\n"
        "assert pathlib.Path(t[0]['brief']).read_text().startswith('# Task')\n"
        "assert '--holds' in a and '--why' in a and '--md' in a\n"
        "lanes=dict(item.split('=',1) for item in a[a.index('--lanes')+1].split(','))\n"
        "assert set(lanes) == {'master', 'unmerged'}\n"
        "for lane in lanes.values():\n"
        " subprocess.run(['git','rev-parse','--verify',lane],check=True)\n"
        "print('synthetic census PASS')\n")
    git(tree, "add", "tools")
    git(tree, "commit", "-qm", "synthetic tool")
    sha = git(tree, "rev-parse", "HEAD")
    monkeypatch.setattr(job, "ROOT", tree)
    spec, inputs, key = job.plan(tree, tasks_file=tasks)
    monkeypatch.setattr(job, "MIRROR", str(tree))
    for suffix in ("head", "linter", "heads/unmerged"):
        git(tree, "update-ref", spec["ref"] + "/" + suffix, sha)
    git(tree, "update-ref", spec["ref"] + "/heads/master", spec["integration_tip"])
    folder, _ = job.stage(spec, inputs, key)
    brief.unlink()  # job has only the staged text
    for _ in range(2):  # rerunning the same owned output folder is safe
        result = subprocess.run([sys.executable, str(folder / "entry.py"), str(folder)], capture_output=True, text=True)
        assert result.returncode == 0, result.stdout + result.stderr
        assert "synthetic census PASS" in result.stdout
        assert "fnlcensus-job: exit=0" in result.stdout
        assert f"lane master {spec['integration_tip']} excluded: merged into integration branch" in result.stdout


# Sanitized historical queue contract: live code tasks and their Step 1 rows.
HOLDS = {
    "astrafar3b": "002 031 050 054 081 109 248",
    "astrafar7": "039 047 051 112 117",
    "fablepass9": "032 037 040 042 049 052",
    "fablepass8fix1": "036 041 058",
    "of3arg1": "046 223",
    "mapcoll1": "067 070 071 072 074 075 076 078 079 081 082 083 084",
    "mojicmd1": "085 086 088 090 091",
    "fp8form1": "028 072",
    "fp7symview1": "027 162",
    "watchfam1": "129 172 191 199 206 231 240",
    "fablepass10": "125 126 127 134 135 136 137 139",
    "opusform3fix1": "235",
    "of1split1": "237",
}
LANES = ["farmhits=5cf7a8c2d9", "decomp=d668634b7d", "lane3=169ff711ed", "lane4=b6ceecd859",
         "lane8=b39f6c16c9", "swfix=915c183ec6"]


def rows_task(folder, name, items):
    """A queued code task whose brief assigns ITEMS, [(F-id, source path, function)], in the fixed `## Rows` item form."""
    brief = folder / ("m7-" + name + "-r1-task.md")
    brief.write_text("# Task m7-" + name + "\n## Rows\n"
                     + "".join(f"{n}. {fid} `{path}` `{func}`\n" for n, (fid, path, func) in enumerate(items, 1)))
    return {"id": "mml-m7-" + name + "-r1", "state": "queued", "role": "code", "brief": str(brief)}


def test_rows_task_form_is_a_hold(tmp_path):
    """The acceptance test below skips without its pinned commits; its brief form must hold rows in any clone."""
    ids = {"main/game:One": "F001", "st09/text_80110000:Two": "F002"}
    items = [("F001", "src/main/game.c", "One"), ("F002", "src/ovl/st09/text_80110000.c", "Two")]
    held, unparsed = fnlcensus.task_holds([rows_task(tmp_path, "x", items)], fnlcensus.Matcher(ids, ids))
    assert held == {key: ["task:m7-x-r1"] for key in ids}
    assert unparsed == {}


def test_backlogplan4_pinned_acceptance(tmp_path):
    revs = ["c135f3b0a9"] + [s.split("=")[1] for s in LANES]
    for rev in revs:
        if not fnlcensus.is_commit(rev):
            pytest.skip("requires repository history at " + rev)
    files = fnlcensus.functional_at("c135f3b0a9")[0]
    items = {r["id"]: (r["id"], files[r["key"]][1], r["key"].split(":", 1)[1]) for r in fnlcensus.census("c135f3b0a9")[1]}
    tasks = [rows_task(tmp_path, name, [items["F" + fid] for fid in ids.split()]) for name, ids in HOLDS.items()]
    _, rows, _, notes = fnlcensus.census("c135f3b0a9", holds=True, tasks=tasks, lanes=LANES)
    assert not notes
    by_id = {r["id"]: r for r in rows}
    promoted = {fid for fid, row in by_id.items() if any(h.startswith("promoted:") for h in row["holds"])}
    assert promoted == {"F" + f for f in "058 093 110 119 128 145 147 171 179 184 190".split()}
    for name, ids in HOLDS.items():
        for fid in ids.split():
            assert "task:m7-" + name + "-r1" in by_id["F" + fid]["holds"]
    # Their passes' tables say plain `Minutes`, which 5681dbddc9 reads as unparsed, so neither true nor false.
    for fid in ("F101", "F062"):
        assert by_id[fid]["exhausted"] is None
        assert any(label == "opusform2" for label, _, _ in by_id[fid]["effort"])
