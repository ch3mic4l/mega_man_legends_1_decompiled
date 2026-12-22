"""tools/mjs/mirrorpush.py (m7-mirrorpush1): a lint job's commits reach the job mirror with at most ONE push under ONE ref,
the pre-push hook's check runs locally first (outside the submit lock), and the job rebuilds exactly the published branches.
m7-mirrorpush1fix1: job.json records every planned branch as kept or excluded (with the hook's reason) and the job checks the
fetched commit against that record first: a changed sha, a branch missing by mistake or an ordinary commit in the bundle's
place is an MJS GAP with no verdict; a branch the hook refused runs and is named.
Fixtures are throwaway git repositories under tmp_path; nothing here touches /mjs or MJS."""
from contextlib import contextmanager
import os
from pathlib import Path
import subprocess
import sys
from types import SimpleNamespace

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path[:0] = [str(ROOT / "tools"), str(ROOT / "tools" / "mjs")]
import mirrorpush as mp  # noqa: E402
import namepreflight_job as nj  # noqa: E402
import reportlint_job as rj  # noqa: E402
import run as mjsrun  # noqa: E402

HOOK = """#!/bin/sh
# Fixture hook: logs what git (or mirrorpush.hook_check) hands it; refuses any pushed commit named in refused.txt.
dir=$(git rev-parse --absolute-git-dir)
status=0
while read lref lsha rref rsha; do
    echo "$lsha" >> "$dir/hook.log"
    if grep -q "$lsha" "$dir/refused.txt" 2>/dev/null; then status=1; fi
done
echo run >> "$dir/hook.runs"
exit $status
"""


def git(cwd, *args, stdin=None):
    return subprocess.run(["git", "-c", "user.name=t", "-c", "user.email=t@t", *map(str, args)], cwd=cwd, check=True,
                          capture_output=True, text=True, input=stdin).stdout.strip()


def branches(tree, count, prefix="lane"):
    """COUNT branches, each one distinct commit on the base. -> {name: sha}."""
    base = git(tree, "rev-parse", "HEAD")
    tree_id = git(tree, "rev-parse", "HEAD^{tree}")
    out = {}
    for i in range(count):
        name = f"{prefix}{i:02d}"
        out[name] = git(tree, "commit-tree", tree_id, "-p", base, "-m", f"work on {name}")
        git(tree, "update-ref", "refs/heads/" + name, out[name])
    return out


def set_hook(tree, text=HOOK, mode=0o755):
    hook = tree / ".git/hooks/pre-push"
    hook.parent.mkdir(exist_ok=True)
    hook.write_text(text)
    hook.chmod(mode)
    return hook


@pytest.fixture
def repo(tmp_path):
    tree = tmp_path / "tree"
    tree.mkdir()
    git(tree, "init", "-q", "-b", "master")
    (tree / "a.txt").write_text("one\n")
    git(tree, "add", "a.txt")
    git(tree, "commit", "-qm", "base")
    set_hook(tree)
    return SimpleNamespace(tree=tree, share=tmp_path / "share", mirror=tmp_path / "share" / "mml.git",
                           head=git(tree, "rev-parse", "HEAD"), tmp=tmp_path)


class Counter:
    """An independent count (not mirrorpush's own stats): pushes seen by wrapping subprocess.run, lock entries, and the
    order of hook runs against lock entries."""

    def __init__(self, monkeypatch, fail=None):
        self.pushes, self.locks, self.events, self.fail = 0, 0, [], fail
        real = subprocess.run

        def run(args, *a, **kw):
            words = [str(x) for x in args]
            if words[0] == "git" and "push" in words:
                self.pushes += 1
                self.events.append("push")
            if words[0].endswith("pre-push"):
                self.events.append("hook")
            if self.fail and self.fail(words):
                return subprocess.CompletedProcess(args, 1, "", "made to fail") if not kw.get("check") else \
                    (_ for _ in ()).throw(subprocess.CalledProcessError(1, args, "", "made to fail"))
            return real(args, *a, **kw)
        monkeypatch.setattr(mp.subprocess, "run", run)

    @contextmanager
    def lock(self, _share):
        self.locks += 1
        self.events.append("lock")
        yield
        self.events.append("unlock")


def plant(repo, sha, ref):
    """Put SHA under REF in the mirror without a push (the mirror fetches it): a fixture state, no hook involved."""
    if not repo.mirror.exists():
        git(repo.tree, "init", "-q", "--bare", repo.mirror)
    git(repo.tree, "update-ref", "refs/plant/tmp", sha)
    git(repo.mirror, "fetch", "-q", "--no-tags", str(repo.tree), f"refs/plant/tmp:{ref}")
    git(repo.tree, "update-ref", "-d", "refs/plant/tmp")


def refs(mirror):
    out = git(mirror, "for-each-ref", "--format=%(refname) %(objectname)") if mirror.exists() else ""
    return dict(line.split() for line in out.splitlines())


def job_of(repo, ref, heads, must=None, required=()):
    """job.json's publication part as a helper's plan makes it: the record of `decide`, then the ref."""
    record = mp.decide(repo.tree, repo.share, heads, required, {"HEAD": repo.head} if must is None else must)
    return {"ref": ref, "heads": dict(heads), "bundle": record}


def published(repo, ref, heads, monkeypatch=None, lock=None):
    """Decide and push as a helper does. -> the job dict."""
    job = job_of(repo, ref, heads)
    mp.push(repo.tree, repo.share, ref, job["bundle"]["parents"], lock or Counter(monkeypatch).lock)
    return job


def job_heads(repo, job):
    """The job side as the entries run it (the text they carry), in a fresh clone. -> ({name: sha} kept, excluded)."""
    scope = {}
    exec(mp.BUNDLE_HEADS, scope)
    clone = repo.tmp / f"clone-{len(list(repo.tmp.glob('clone-*')))}"
    clone.mkdir()
    git(clone, "init", "-q")
    return scope["bundle_heads"](clone, job, "file://" + str(repo.mirror))


# ---- the 70-branch fixture: pushes and refs ------------------------------------------------------------------------------

def test_70_branches_are_one_push_and_one_ref(repo, monkeypatch):
    """70 branches, two of them refused by the hook: ONE push, ONE ref, the two left out by name, and the job rebuilds
    exactly the 68 others. The old form made 72 pushes and 70 refs for the same set."""
    heads = branches(repo.tree, 70)
    (repo.tree / ".git/refused.txt").write_text(heads["lane07"] + "\n" + heads["lane41"] + "\n")
    count, stats = Counter(monkeypatch), {}
    must = {"HEAD": repo.head, "refs/heads/lane00": heads["lane00"]}
    optional = {n: s for n, s in heads.items() if n != "lane00"}
    bundle, left = mp.publish(repo.tree, repo.share, "refs/mjs/reportlint-k1", must, optional, count.lock, stats)
    assert left == ["lane07", "lane41"]
    assert stats["hook_runs"] < 30                                              # found by halving, not one run per branch
    assert count.pushes == 1 and stats["pushes"] == 1 and count.locks == 1
    assert refs(repo.mirror) == {"refs/mjs/reportlint-k1": bundle} and stats["refs"] == 1
    parents = set(git(repo.mirror, "rev-list", "--parents", "-n", "1", bundle).split()[1:])
    assert parents == {repo.head, *heads.values()} - {heads["lane07"], heads["lane41"]}
    # every hook run but the real push's own came before the lock was taken
    assert count.events.index("lock") > max(i for i, e in enumerate(count.events) if e == "hook")
    assert count.events[count.events.index("lock"):] == ["lock", "push", "unlock"]
    kept, excluded = job_heads(repo, job_of(repo, "refs/mjs/reportlint-k1", heads))
    assert kept == {n: s for n, s in heads.items() if n not in ("lane07", "lane41")} and set(excluded) == {"lane07", "lane41"}


def test_a_second_job_of_the_same_commits_pushes_nothing_and_takes_no_lock(repo, monkeypatch):
    heads = branches(repo.tree, 70)
    count = Counter(monkeypatch)
    mp.publish(repo.tree, repo.share, "refs/mjs/reportlint-k1", {"HEAD": repo.head}, heads, count.lock)
    assert (count.pushes, count.locks) == (1, 1)
    stats = {}
    bundle, left = mp.publish(repo.tree, repo.share, "refs/mjs/namepreflight-k2", {"HEAD": repo.head}, heads, count.lock, stats)
    assert (count.pushes, count.locks, left) == (1, 1, []) and stats == {"pushes": 0, "refs": 1, "lock_s": 0.0, "hook_runs": 1}
    assert refs(repo.mirror) == {"refs/mjs/reportlint-k1": bundle, "refs/mjs/namepreflight-k2": bundle}
    assert job_heads(repo, job_of(repo, "refs/mjs/namepreflight-k2", heads)) == (heads, {})


def test_the_hook_runs_before_a_skipped_push_too(repo, monkeypatch):
    """The mirror holds every commit, so nothing is pushed; a branch the hook now refuses is still left out."""
    heads = branches(repo.tree, 4)
    count = Counter(monkeypatch)
    mp.publish(repo.tree, repo.share, "refs/mjs/a", {"HEAD": repo.head}, heads, count.lock)
    (repo.tree / ".git/refused.txt").write_text(heads["lane02"] + "\n")
    _bundle, left = mp.publish(repo.tree, repo.share, "refs/mjs/b", {"HEAD": repo.head}, heads, count.lock)
    assert left == ["lane02"] and count.pushes == 1
    kept, excluded = job_heads(repo, job_of(repo, "refs/mjs/b", heads))
    assert kept == {n: s for n, s in heads.items() if n != "lane02"} and list(excluded) == ["lane02"]


def test_the_real_push_runs_the_git_hook(repo, monkeypatch):
    heads = branches(repo.tree, 2)
    bundle, _ = mp.publish(repo.tree, repo.share, "refs/mjs/a", {"HEAD": repo.head}, heads, Counter(monkeypatch).lock)
    assert bundle in (repo.tree / ".git/hook.log").read_text().split()         # git itself handed the hook the pushed bundle


def test_existing_refs_of_the_mirror_are_untouched(repo, monkeypatch):
    """A queued job of the old form keeps its refs (one per branch under its own key): publishing changes none of them."""
    heads = branches(repo.tree, 3)
    for name, sha in heads.items():
        plant(repo, sha, f"refs/mjs/reportlint-old/heads/{name}")
    before = refs(repo.mirror)
    bundle, _ = mp.publish(repo.tree, repo.share, "refs/mjs/reportlint-new", {"HEAD": repo.head}, heads,
                           Counter(monkeypatch).lock)
    assert refs(repo.mirror) == {**before, "refs/mjs/reportlint-new": bundle}


# ---- (a) identity -------------------------------------------------------------------------------------------------------

def test_bundle_identity_is_the_set_of_commits(repo):
    heads = branches(repo.tree, 3)
    where = ["-C", str(repo.tree)]
    shas = list(heads.values())
    one = mp.bundle_commit(where, shas)
    assert one == mp.bundle_commit(where, shas[::-1] + shas[:1])               # order and repeats do not matter
    assert one != mp.bundle_commit(where, shas[:2])                            # one commit fewer
    assert one != mp.bundle_commit(where, shas[:2] + [repo.head])              # one commit changed


def test_push_decision_follows_each_commit(repo, monkeypatch):
    """Skipping the push is decided by every needed commit: one the mirror lacks means a push."""
    heads = branches(repo.tree, 3)
    count = Counter(monkeypatch)
    mp.publish(repo.tree, repo.share, "refs/mjs/a", {"HEAD": repo.head}, heads, count.lock)
    more = branches(repo.tree, 1, prefix="late")
    mp.publish(repo.tree, repo.share, "refs/mjs/b", {"HEAD": repo.head}, {**heads, **more}, count.lock)
    assert count.pushes == 2


# ---- (b) fail closed, (c) exit status, (f) input states --------------------------------------------------------------------

def test_refused_required_commit_is_an_error_with_no_push(repo, monkeypatch):
    heads = branches(repo.tree, 3)
    (repo.tree / ".git/refused.txt").write_text(heads["lane01"] + "\n")
    count = Counter(monkeypatch)
    with pytest.raises(mp.PublishError, match="refused refs/heads/lane01"):
        mp.publish(repo.tree, repo.share, "refs/mjs/a", {"refs/heads/lane01": heads["lane01"]}, heads, count.lock)
    assert (count.pushes, count.locks) == (0, 0) and not repo.mirror.exists()


def test_hook_states(repo):
    """The closed list: no hook file and a non-executable one accept (git runs no hook); exit 0 accepts; any other exit and
    a hook that cannot be started refuse."""
    hook = repo.tree / ".git/hooks/pre-push"
    check = lambda: mp.hook_check(repo.tree, [repo.head], "refs/mjs/a", repo.mirror)  # noqa: E731
    assert check()                                                              # exit 0
    set_hook(repo.tree, "#!/bin/sh\nexit 3\n")
    assert not check()                                                          # another exit
    set_hook(repo.tree, "#!/no/such/interpreter\n")
    assert not check()                                                          # cannot be started
    set_hook(repo.tree, "#!/bin/sh\nexit 3\n", mode=0o644)
    assert mp.hook_file(repo.tree) is None and check()                          # not executable: git runs none
    hook.unlink()
    assert mp.hook_file(repo.tree) is None and check()                          # absent


def test_hook_path_follows_core_hookspath(repo):
    hooks = repo.tree / "myhooks"
    hooks.mkdir()
    (hooks / "pre-push").write_text("#!/bin/sh\nexit 1\n")
    (hooks / "pre-push").chmod(0o755)
    git(repo.tree, "config", "core.hooksPath", "myhooks")
    assert mp.hook_file(repo.tree) == hooks / "pre-push"
    assert not mp.hook_check(repo.tree, [repo.head], "refs/mjs/a", repo.mirror)


def test_hook_that_refuses_only_the_set_is_an_error(repo, monkeypatch):
    set_hook(repo.tree, "#!/bin/sh\n[ \"$(wc -l)\" -le 1 ]\n")                  # refuses two lines, accepts each alone
    heads = branches(repo.tree, 2)
    with pytest.raises(mp.PublishError, match="together and none alone"):
        mp.publish(repo.tree, repo.share, "refs/mjs/a", {"HEAD": repo.head}, heads, Counter(monkeypatch).lock)


def test_mirror_states(repo, monkeypatch):
    """Absent: made, one push. Holds every commit: no push. Lacks one: one push. Not a repository: an error, no ref."""
    heads = branches(repo.tree, 2)
    assert not mp.mirror_holds(repo.mirror, heads.values())                      # absent
    count = Counter(monkeypatch)
    mp.publish(repo.tree, repo.share, "refs/mjs/a", {"HEAD": repo.head}, heads, count.lock)
    assert count.pushes == 1 and mp.mirror_holds(repo.mirror, heads.values())    # holds
    late = branches(repo.tree, 1, prefix="late")
    assert not mp.mirror_holds(repo.mirror, [*heads.values(), *late.values()])  # lacks one
    broken = repo.tmp / "broken"
    (broken / "mml.git").mkdir(parents=True)                                     # a folder that is no repository
    assert not mp.mirror_holds(broken / "mml.git", heads.values())
    with pytest.raises(mp.PublishError, match="refused the bundle"):
        mp.publish(repo.tree, broken, "refs/mjs/a", {"HEAD": repo.head}, heads, count.lock)


def test_empty_set_is_an_error(repo):
    with pytest.raises(mp.PublishError, match="no commit"):
        mp.bundle_commit(["-C", str(repo.tree)], [])


CHILDREN = {
    "hash-object": (lambda w: "hash-object" in w, subprocess.CalledProcessError),
    "commit-tree": (lambda w: "commit-tree" in w, subprocess.CalledProcessError),
    "hook path": (lambda w: "--git-path" in w, subprocess.CalledProcessError),
    "push": (lambda w: "push" in w, mp.PublishError),
    "init": (lambda w: "init" in w, subprocess.CalledProcessError),
}


@pytest.mark.parametrize("child", sorted(CHILDREN))
def test_each_failing_child_stops_a_first_publish(repo, monkeypatch, child):
    """One child at a time exits non-zero: the publish raises, never returns a bundle."""
    fail, error = CHILDREN[child]
    heads = branches(repo.tree, 2)
    count = Counter(monkeypatch, fail=fail)
    with pytest.raises(error):
        mp.publish(repo.tree, repo.share, "refs/mjs/a", {"HEAD": repo.head}, heads, count.lock)
    assert "refs/mjs/a" not in refs(repo.mirror)


def test_failing_update_ref_stops_a_skipped_push(repo, monkeypatch):
    heads = branches(repo.tree, 2)
    mp.publish(repo.tree, repo.share, "refs/mjs/a", {"HEAD": repo.head}, heads, Counter(monkeypatch).lock)
    count = Counter(monkeypatch, fail=lambda w: "update-ref" in w)
    with pytest.raises(subprocess.CalledProcessError):
        mp.publish(repo.tree, repo.share, "refs/mjs/b", {"HEAD": repo.head}, heads, count.lock)
    assert "refs/mjs/b" not in refs(repo.mirror)


def test_failing_mirror_read_means_a_push_not_a_skip(repo, monkeypatch):
    """rev-list on the mirror failing is `not held`: the push is made (never a skipped push on an unknown)."""
    heads = branches(repo.tree, 2)
    mp.publish(repo.tree, repo.share, "refs/mjs/a", {"HEAD": repo.head}, heads, Counter(monkeypatch).lock)
    count = Counter(monkeypatch, fail=lambda w: "rev-list" in w)
    mp.publish(repo.tree, repo.share, "refs/mjs/b", {"HEAD": repo.head}, heads, count.lock)
    assert count.pushes == 1


def test_failing_hook_child_is_a_refusal(repo, monkeypatch):
    heads = branches(repo.tree, 2)
    count = Counter(monkeypatch, fail=lambda w: w[0].endswith("pre-push"))
    with pytest.raises(mp.PublishError, match="refused HEAD"):
        mp.publish(repo.tree, repo.share, "refs/mjs/a", {"HEAD": repo.head}, heads, count.lock)
    assert count.pushes == 0


def test_bring_from_another_repository(repo):
    """The linter's commit from a repository that shares no objects with the tree: brought (objects only), or an error."""
    other = repo.tmp / "other"
    other.mkdir()
    git(other, "init", "-q", "-b", "master")
    (other / "b.txt").write_text("two\n")
    git(other, "add", "b.txt")
    git(other, "commit", "-qm", "the linter")
    sha = git(other, "rev-parse", "HEAD")
    before = git(repo.tree, "for-each-ref")
    mp.bring(repo.tree, sha, other)
    assert git(repo.tree, "cat-file", "-t", sha) == "commit" and git(repo.tree, "for-each-ref") == before
    mp.bring(repo.tree, sha, repo.tmp / "nowhere")                               # already there: nothing to fetch
    with pytest.raises(mp.PublishError, match="cannot bring"):
        mp.bring(repo.tree, "1" * 40, other)


# ---- (d) oracle, (e) foreign syntax: the job side ---------------------------------------------------------------------------

def test_entries_carry_the_job_side_text():
    """Each entry is staged as one file, so it holds its own copy of BUNDLE_HEADS: the copies must not drift."""
    body = mp.BUNDLE_HEADS.strip("\n")
    for name in ("reportlint_entry.py", "namepreflight_entry.py"):
        assert body in (ROOT / "tools/mjs" / name).read_text(), name
    indented = "".join("    " + line + "\n" if line.strip() else "\n" for line in body.splitlines())
    assert indented in (ROOT / "tools/mjs/fnlcensus_job.py").read_text()


GAP = "bundle-heads: MJS GAP: .*no lint verdict"


def test_the_job_gets_the_kept_branches_and_the_excluded_ones_by_name(repo, monkeypatch):
    """A branch the hook refused: the job runs, has the other branches, and is handed the refused one with its sha and the
    hook's own reason (the entries print it in the lint's output)."""
    heads = branches(repo.tree, 5)
    (repo.tree / ".git/refused.txt").write_text(heads["lane03"] + "\n")
    set_hook(repo.tree, HOOK.replace("exit $status", '[ $status = 0 ] || echo "fixture: layout rule refuses a tip" >&2\n'
                                                     "exit $status"))
    job = published(repo, "refs/mjs/a", heads, monkeypatch)
    kept, excluded = job_heads(repo, job)
    assert kept == {n: s for n, s in heads.items() if n != "lane03"}
    assert excluded == {"lane03": {"sha": heads["lane03"],
                                   "reason": "pre-push hook exit 1: fixture: layout rule refuses a tip"}}
    assert set(job["bundle"]["kept"]) | set(job["bundle"]["excluded"]) == set(heads)


def test_one_changed_planned_sha_is_a_gap(repo, monkeypatch):
    """The review's case: one planned lane sha changed in job.json. Before, the other branches came back as if nothing were
    wrong; now each place the sha could be changed (the planned map, the kept map, both, the parents too) is a GAP."""
    heads = branches(repo.tree, 3)
    job = published(repo, "refs/mjs/a", heads, monkeypatch)
    assert job_heads(repo, job) == (heads, {})                                   # the control: unchanged, it runs
    other = repo.head[::-1]
    planned = {**job, "heads": {**heads, "lane01": other}}
    with pytest.raises(SystemExit, match=GAP):
        job_heads(repo, planned)
    record = {**job["bundle"], "kept": {**job["bundle"]["kept"], "lane01": other}}
    with pytest.raises(SystemExit, match=GAP):
        job_heads(repo, {**job, "bundle": record})
    with pytest.raises(SystemExit, match="lane01 .* is not a planned parent"):
        job_heads(repo, {**planned, "bundle": record})
    parents = sorted(set(job["bundle"]["parents"]) - {heads["lane01"]} | {other})
    with pytest.raises(SystemExit, match="its parents are not exactly the 4 planned commits"):
        job_heads(repo, {**planned, "bundle": {**record, "parents": parents}})


@pytest.mark.parametrize("change", ["dropped", "added", "moved to excluded", "excluded without a reason", "no record",
                                    "kept and excluded"])
def test_a_branch_missing_or_extra_by_mistake_is_a_gap(repo, monkeypatch, change):
    """Every planned branch is kept or excluded with the hook's reason, and nothing else is: an omission is never read as
    an exclusion."""
    heads = branches(repo.tree, 3)
    job = published(repo, "refs/mjs/a", heads, monkeypatch)
    record = {k: dict(v) if isinstance(v, dict) else list(v) for k, v in job["bundle"].items()}
    if change == "dropped":
        del record["kept"]["lane02"]
    elif change == "added":
        record["kept"]["extra"] = heads["lane00"]
    elif change == "moved to excluded":
        record["excluded"]["lane02"] = {"sha": repo.head, "reason": "made up"}
        del record["kept"]["lane02"]
    elif change == "excluded without a reason":
        record["excluded"]["lane02"] = {"sha": record["kept"].pop("lane02"), "reason": ""}
    elif change == "kept and excluded":
        record["excluded"]["lane02"] = {"sha": heads["lane02"], "reason": "made up"}
    with pytest.raises(SystemExit, match=GAP):
        job_heads(repo, {**job, "bundle": None if change == "no record" else record})


def test_an_ordinary_commit_in_place_of_the_bundle_is_a_gap(repo, monkeypatch):
    """The review's second case: the job's ref points at an ordinary commit with a parent (before: accepted as a bundle).
    Three stand-ins, each with exactly the planned parents: a commit with a real tree, one with the empty tree under
    another identity, and (the control) the bundle itself."""
    heads = branches(repo.tree, 2)
    job = job_of(repo, "refs/mjs/a", heads)
    parents = [a for p in job["bundle"]["parents"] for a in ("-p", p)]
    ordinary = git(repo.tree, "commit-tree", git(repo.tree, "rev-parse", "HEAD^{tree}"), *parents, "-m", "a merge")
    plant(repo, ordinary, "refs/mjs/a")
    with pytest.raises(SystemExit, match="MJS GAP: refs/mjs/a is not a bundle commit .an ordinary commit"):
        job_heads(repo, job)
    empty = git(repo.tree, "hash-object", "-t", "tree", "-w", "--stdin", stdin="")
    plant(repo, git(repo.tree, "commit-tree", empty, *parents, "-m", mp.MESSAGE), "refs/mjs/b")
    with pytest.raises(SystemExit, match="MJS GAP: refs/mjs/b is not a bundle commit"):
        job_heads(repo, {**job, "ref": "refs/mjs/b"})
    plant(repo, heads["lane00"], "refs/mjs/c")                                   # a lane tip itself: one parent, real tree
    with pytest.raises(SystemExit, match="MJS GAP: refs/mjs/c is not a bundle commit"):
        job_heads(repo, {**job, "ref": "refs/mjs/c"})
    plant(repo, mp.bundle_commit(["-C", str(repo.tree)], job["bundle"]["parents"]), "refs/mjs/d")
    assert job_heads(repo, {**job, "ref": "refs/mjs/d"}) == (heads, {})


def test_a_bundle_of_other_commits_is_a_gap(repo, monkeypatch):
    """A true bundle commit whose parents are not the planned ones (one more, one fewer) is not this job's bundle."""
    heads = branches(repo.tree, 3)
    job = job_of(repo, "refs/mjs/a", heads)
    more = [*job["bundle"]["parents"], *branches(repo.tree, 1, "late").values()]
    for ref, shas in (("refs/mjs/a", job["bundle"]["parents"][:-1]), ("refs/mjs/b", more)):
        plant(repo, mp.bundle_commit(["-C", str(repo.tree)], shas), ref)
        with pytest.raises(SystemExit, match="its parents are not exactly the 4 planned commits"):
            job_heads(repo, {**job, "ref": ref})


def test_the_job_side_identity_is_the_publisher_s(repo):
    """The text the entries carry names the bundle's identity itself (it cannot import this module): it must be IDENT's."""
    who = f"{mp.IDENT['GIT_AUTHOR_NAME']} <{mp.IDENT['GIT_AUTHOR_EMAIL']}> {mp.IDENT['GIT_AUTHOR_DATE']}"
    assert f'who = "{who}"' in mp.BUNDLE_HEADS
    assert who == f"{mp.IDENT['GIT_COMMITTER_NAME']} <{mp.IDENT['GIT_COMMITTER_EMAIL']}> {mp.IDENT['GIT_COMMITTER_DATE']}"


@pytest.mark.parametrize("count", [1, 2])
def test_bundle_line_forms_accepted(repo, monkeypatch, count):
    """A bundle of one parent and of several are both bundles."""
    heads = branches(repo.tree, count)
    job = job_of(repo, "refs/mjs/a", heads, must={})
    plant(repo, mp.bundle_commit(["-C", str(repo.tree)], heads.values()), "refs/mjs/a")
    assert job_heads(repo, job) == (heads, {})


def test_a_ref_that_is_no_bundle_is_refused(repo):
    """A root commit (no parents) is not a bundle: the job stops."""
    plant(repo, repo.head, "refs/mjs/a")
    with pytest.raises(SystemExit, match="MJS GAP: refs/mjs/a is not a bundle commit"):
        job_heads(repo, job_of(repo, "refs/mjs/a", {"master": repo.head}))


def test_a_missing_ref_fails_the_job(repo):
    git(repo.tree, "init", "-q", "--bare", repo.mirror)
    with pytest.raises(subprocess.CalledProcessError):
        job_heads(repo, job_of(repo, "refs/mjs/none", {"master": repo.head}))


def test_decide_records_every_planned_branch_and_pushes_nothing(repo, monkeypatch):
    """`decide` alone: the record, required names and labels, and no push, lock or mirror."""
    heads = branches(repo.tree, 6)
    (repo.tree / ".git/refused.txt").write_text(heads["lane02"] + "\n" + heads["lane05"] + "\n")
    count = Counter(monkeypatch)
    record = mp.decide(repo.tree, repo.share, heads, ["lane00"], {"HEAD": repo.head}, {"the linter revision": "9" * 40})
    assert set(record["kept"]) == {"lane00", "lane01", "lane03", "lane04"} and set(record["excluded"]) == {"lane02", "lane05"}
    assert all(left["sha"] == heads[name] and left["reason"].startswith("pre-push hook exit 1")
               for name, left in record["excluded"].items())
    assert record["parents"] == sorted({repo.head, "9" * 40, *record["kept"].values()})   # the unchecked parent is planned
    assert (count.pushes, count.locks) == (0, 0) and not repo.mirror.exists()
    assert mp.decide(repo.tree, repo.share, heads, ["lane00"], {"HEAD": repo.head}) == \
        mp.decide(repo.tree, repo.share, heads, ["lane00"], {"HEAD": repo.head})          # the same set, the same record
    with pytest.raises(mp.PublishError, match="refused lane02"):
        mp.decide(repo.tree, repo.share, heads, ["lane02"])
    (repo.tree / ".git/refused.txt").write_text(repo.head + "\n")
    with pytest.raises(mp.PublishError, match="refused HEAD"):
        mp.decide(repo.tree, repo.share, heads, [], {"HEAD": repo.head})


def test_a_late_parent_is_shown_to_the_hook_before_the_push(repo, monkeypatch):
    """The linter revision (not in the tree at plan time) is a planned parent; `push` shows it to the hook first."""
    heads = branches(repo.tree, 2)
    late = branches(repo.tree, 1, "tool")["tool00"]
    record = mp.decide(repo.tree, repo.share, heads, also={"the linter revision": late})
    (repo.tree / ".git/refused.txt").write_text(late + "\n")
    count = Counter(monkeypatch)
    with pytest.raises(mp.PublishError, match="refused the linter revision"):
        mp.push(repo.tree, repo.share, "refs/mjs/a", record["parents"], count.lock, late={"the linter revision": late})
    assert count.pushes == 0 and not refs(repo.mirror)
    with pytest.raises(mp.PublishError, match="not a parent of the planned bundle"):
        mp.push(repo.tree, repo.share, "refs/mjs/a", record["parents"], count.lock, late={"x": repo.head})
    (repo.tree / ".git/refused.txt").write_text("")
    mp.push(repo.tree, repo.share, "refs/mjs/a", record["parents"], count.lock, late={"the linter revision": late})
    assert count.pushes == 1 and list(refs(repo.mirror)) == ["refs/mjs/a"]


# ---- the publishers that use it ------------------------------------------------------------------------------------------

def lint_job(repo, heads, branch="lane00"):
    return {"tree": str(repo.tree), "head": heads[branch], "linter": repo.head, "branch": branch, "heads": heads,
            "ref": "refs/mjs/reportlint-k"}


def test_reportlint_publish_is_one_push_one_ref_with_notes(repo, monkeypatch, capsys):
    heads = branches(repo.tree, 70)
    (repo.tree / ".git/refused.txt").write_text(heads["lane33"] + "\n")
    monkeypatch.setattr(mjsrun, "SHARE", repo.share)
    monkeypatch.setattr(mjsrun, "image_tag", lambda: "localhost/mml-job:test")
    monkeypatch.setattr(rj, "ROOT", repo.tree)
    count = Counter(monkeypatch)
    job = lint_job(repo, heads)
    rj.settle(job)
    assert rj.publish(job) == "localhost/mml-job:test"
    assert count.pushes == 1 and list(refs(repo.mirror)) == ["refs/mjs/reportlint-k"]
    err = capsys.readouterr().err
    assert err.count("not published") == 1 and f"refs/heads/lane33 {heads['lane33']} not published" in err
    kept, excluded = job_heads(repo, job)                                        # the job: runs, and is told the name
    assert set(kept) == set(heads) - {"lane33"} and list(excluded) == ["lane33"]
    with pytest.raises(rj.Refused, match="no publication record"):
        rj.publish(lint_job(repo, heads))


def test_reportlint_publish_refuses_the_own_branch(repo, monkeypatch):
    heads = branches(repo.tree, 5)
    (repo.tree / ".git/refused.txt").write_text(heads["lane00"] + "\n")
    monkeypatch.setattr(mjsrun, "SHARE", repo.share)
    monkeypatch.setattr(rj, "ROOT", repo.tree)
    count = Counter(monkeypatch)
    with pytest.raises(rj.Refused, match="refused HEAD .*nothing submitted"):
        rj.settle(lint_job(repo, heads))
    assert count.pushes == 0 and not refs(repo.mirror)


def test_namepreflight_publish_is_one_push_one_ref(repo, monkeypatch, capsys):
    heads = {"master": repo.head, **branches(repo.tree, 70)}
    (repo.tree / ".git/refused.txt").write_text(heads["lane33"] + "\n")
    monkeypatch.setattr(mjsrun, "SHARE", repo.share)
    monkeypatch.setattr(mjsrun, "image_tag", lambda: "localhost/mml-job:test")
    monkeypatch.setattr(nj, "TOOL_REPO", repo.tree)
    count = Counter(monkeypatch)
    job = {"tree": str(repo.tree), "integration": "master", "branch": "lane00", "heads": heads, "base": repo.head,
           "tip": heads["lane00"], "tool": repo.head, "ref": "refs/mjs/namepreflight-k"}
    settle = lambda j: rj.settle(j, required=["master", "lane00"], must={"BASE": j["base"], "TIP": j["tip"]},  # noqa: E731
                                 also={"the tool revision": j["tool"]})
    settle(job)
    assert nj.publish(job) == "localhost/mml-job:test"
    assert count.pushes == 1 and list(refs(repo.mirror)) == ["refs/mjs/namepreflight-k"]
    assert f"heads/lane33 {heads['lane33']} not published" in capsys.readouterr().err
    kept, excluded = job_heads(repo, job)
    assert set(kept) == set(heads) - {"lane33"} and list(excluded) == ["lane33"]
    (repo.tree / ".git/refused.txt").write_text(heads["master"] + "\n")
    with pytest.raises(rj.Refused, match="refused (BASE|master)"):
        settle({**job, "ref": "refs/mjs/namepreflight-k2"})


def test_gate_tips_take_the_lock_only_for_a_push(repo, monkeypatch, capsys):
    """tools/mjs/gate.py publish_tips: tips the mirror holds are tested outside the lock; only a missing one takes it."""
    import gate
    heads = branches(repo.tree, 3)
    monkeypatch.setattr(mjsrun, "SHARE", repo.share)
    monkeypatch.setattr(gate, "ROOT", repo.tree)
    locks = []

    @contextmanager
    def lock(_share):
        locks.append(1)
        yield
    monkeypatch.setattr(mjsrun, "submit_lock", lock)
    tips = list(heads.items())
    assert gate.publish_tips(tips) == tips and len(locks) == 1                   # first time: pushed under the lock
    assert gate.publish_tips(tips) == tips and len(locks) == 1                   # all held: no lock at all
    late = list(branches(repo.tree, 1, prefix="late").items())
    assert gate.publish_tips(tips + late) == tips + late and len(locks) == 2
    set_hook(repo.tree, "#!/bin/sh\nexit 1\n")
    gone = list(branches(repo.tree, 1, prefix="bad").items())
    assert gate.publish_tips(tips + gone) == tips                                # a refused tip is dropped with its note
    assert "not published, left out of branchclash" in capsys.readouterr().err
    assert os.path.isdir(repo.mirror)
