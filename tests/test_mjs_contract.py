"""m7-mjscontract1 (retro 2026-12-13 proposal 1): one fake-MJS contract test for the farm preparation route.

Each case drives the real `tools/mjs/run.py` host side (MJS faked: `mjs run` returns one job per --key, `mjs wait` its exit),
the real `tools/mjs/portable_code.py` preparation (stage, tool closure, record, collect) on a tiny invented repository, and the
real `tools/mjs/runprune.py` reservation, through the shared state two preparation jobs can meet: two keys at once for one
base commit, a folder another key made, an executable-bit-only change, a preparation folder without `record.json`, a recipe
(key input) change and a checkout moved after the verdicts were staged. No real MJS, no network, no /mjs path: tmp dirs only.
The fixtures of tests/test_gate_portable.py (fake_host, prepared, tiny_repo) are reused, not copied.

A case the current code fails is marked xfail(strict=True) with its reason (the brief: a fix is a follow-up row, not this task).
Every task that touches tools/mjs/run.py or tools/mjs/portable_code* runs this module and adds a case for each new shared-state
path (docs/lane-rules.md, Coder rules)."""
import json
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tarfile
import threading
import time

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools" / "mjs"))
import portable_code  # noqa: E402
import portable_code_entry  # noqa: E402
import run as runner  # noqa: E402
import runprune  # noqa: E402
from test_gate_portable import CODE_ARGV, R, SPLIT, fake_host, prepared, tiny_repo  # noqa: E402

GIT_ENV = {**os.environ, "GIT_AUTHOR_NAME": "t", "GIT_AUTHOR_EMAIL": "t@t", "GIT_COMMITTER_NAME": "t",
           "GIT_COMMITTER_EMAIL": "t@t"}


def git(repo, *args):
    return subprocess.check_output(["git", "-c", "core.hooksPath=/dev/null", *args], cwd=repo, env=GIT_ENV, text=True).strip()


@pytest.fixture
def closure(tmp_path, monkeypatch):
    """The tool closure's sources faked as two small files (real write_tar, fingerprint, index and cache); no ldd/objdump scan
    and no hygiene run (check_layout) on the invented repository. Returns the sources folder."""
    src = tmp_path / "toolsrc"
    src.mkdir()
    (src / "ninja").write_bytes(b"n" * 100)
    (src / "make").write_bytes(b"m" * 50)
    monkeypatch.setattr(portable_code, "tool_sources", lambda root: {"bin/ninja": src / "ninja", "bin/make": src / "make"})
    monkeypatch.setattr(portable_code, "close_libraries", lambda files: (2, 17))
    monkeypatch.setattr(portable_code, "check_layout", lambda shas, root: None)
    return src


def repo_at(tmp_path):
    repo = tmp_path / "repo"
    repo.mkdir()
    return repo, tiny_repo(repo)


def reserve(sha, command, base, image="img"):
    """The submitting host's half: reserve the key folder (runprune.reserve, under its flock). Returns the key."""
    return runprune.reserve(base, portable_code.prep_key(sha, (), command, SPLIT, "d" * 64, image))


def run_prep(repo, sha, command, base, key):
    """The preparation job's half: prepare() inside the reserved folder. Returns (key, record)."""
    return key, portable_code.prepare(key, sha, [], command, "/x/" + SPLIT, "d" * 64, "split", base / key, root=repo)


def real_prep(repo, sha, command, base, image="img"):
    """One preparation job as MJS would run it: the host reserves the key folder (runprune.reserve), the job runs prepare()
    in it. Returns (key, record)."""
    return run_prep(repo, sha, command, base, reserve(sha, command, base, image))


def tar_modes(tar):
    with tarfile.open(tar) as archive:
        return {m.name: m.mode for m in archive.getmembers()}


# --- 1. two preparation keys submitted at once for one base commit --------------------------------------------------------
def test_two_prep_keys_for_one_base_commit_prepare_at_once(tmp_path, monkeypatch, closure):
    """Two commands at one revision are two keys; their preparations overlap (both inside the closure build at the same
    time, then staging against the same repository: git's temporary bundle refs) and each still ends with its own complete,
    collectable folder, and no temporary ref is left behind."""
    repo, sha = repo_at(tmp_path)
    base = tmp_path / "prep-base"
    # The host reserves the two keys one after the other (one submitting process); only the two jobs overlap. A reservation
    # inside the threads made this case time-dependent on an NFS tmp dir (farm run 261213-091002-918159: a blocked flock
    # outlasted the barrier). The generous timeout only bounds a hang.
    barrier = threading.Barrier(2, timeout=300)
    real_write_tar = portable_code.write_tar

    def overlapping(*a, **k):
        barrier.wait()
        return real_write_tar(*a, **k)
    monkeypatch.setattr(portable_code, "write_tar", overlapping)
    commands = (["ninja"], ["make", "check"])
    keys = {tuple(c): reserve(sha, c, base) for c in commands}
    results, errors = {}, []

    def one(command):
        try:
            results[tuple(command)] = run_prep(repo, sha, command, base, keys[tuple(command)])
        except BaseException as error:  # noqa: BLE001 - reported below
            errors.append(error)
    threads = [threading.Thread(target=one, args=(c,)) for c in commands]
    for t in threads:
        t.start()
    for t in threads:
        t.join(600)
    assert not errors and len(results) == 2
    (key_a, rec_a), (key_b, rec_b) = results[("ninja",)], results[("make", "check")]
    assert key_a != key_b and rec_a["staged"] != rec_b["staged"]
    for key, rec, command in ((key_a, rec_a, ["ninja"]), (key_b, rec_b, ["make", "check"])):
        staged, _digest, tools, got = portable_code.collect(key, sha, [], command, SPLIT, base)
        assert got == rec and staged.parent == base / key and tools.parent == base / key
        assert json.loads((staged / "manifest.json").read_text())["command"] == command
        assert portable_code.sha256_file(tools / "tools.tar") == rec["tools_sha256"]
        assert subprocess.run(["git", "bundle", "verify", "-q", str(staged / "repo.bundle")], cwd=repo,
                              capture_output=True).returncode == 0
    assert rec_a["tools_sha256"] == rec_b["tools_sha256"]          # one closure content, each key its own copy or link
    assert git(repo, "for-each-ref", "refs/mjs-portable") == ""


def test_two_host_submissions_at_once_get_their_own_folders(tmp_path, monkeypatch):
    """run.py's host side: two submissions for one revision prepared before either is finished (code_portable_prepare twice,
    then both finishers) reserve two folders, wait on two jobs and submit each portable job with its own staged inputs."""
    calls, _snap = fake_host(tmp_path, monkeypatch)
    base = tmp_path / "prep-base"
    opts = ["-d", "-c", "4", "-m", "8G", "-t", "1h", "--key", "k1"]
    cmd_a, cmd_b = ["bash", "-c", "ninja"], ["bash", "-c", "make pc-check"]
    pending = [runner.code_portable_prepare(R, opts, c, []) for c in (cmd_a, cmd_b)]
    assert pending[0]["key"] != pending[1]["key"] and pending[0]["job"] != pending[1]["job"]
    assert sorted(p.name for p in base.iterdir() if not p.name.startswith(".")) == sorted(p["key"] for p in pending)
    staged = {}
    for p, cmd in zip(pending, (cmd_a, cmd_b)):                    # both preparation jobs finish
        key, staged[key], _tools, _rec = prepared(base, R, (), cmd)
        assert key == p["key"]
    assert [runner.code_portable_finish(p) for p in reversed(pending)] == [0, 0]
    waits = [c for c in calls if c[:2] == ["mjs", "wait"]]
    assert [w[2] for w in waits] == [pending[1]["job"], pending[0]["job"]]
    codes = [c for c in calls if "--portable" in c]
    assert len(codes) == 2
    for code, p in zip(codes, reversed(pending)):
        assert str(staged[p["key"]]) in code
        assert all(str(base / other["key"]) not in " ".join(code) for other in pending if other is not p)


# --- 2. a folder made by ANOTHER key ------------------------------------------------------------------------------------
def test_folder_made_by_another_key_is_shared_safely_and_never_taken_as_own(tmp_path, monkeypatch, closure):
    """Key B's preparation may hard-link the identical closure key A left (share_tools), but B's record names only B's folder;
    pruning A afterwards leaves B whole; and a key whose own preparation has not run never borrows A's record."""
    repo, sha = repo_at(tmp_path)
    base = tmp_path / "prep-base"
    key_a, rec_a = real_prep(repo, sha, ["ninja"], base)
    key_b, rec_b = real_prep(repo, sha, ["make"], base)
    tar_a, tar_b = base / key_a / rec_a["tools"] / "tools.tar", base / key_b / rec_b["tools"] / "tools.tar"
    assert tar_a.stat().st_ino == tar_b.stat().st_ino               # the closure A made, linked into B's own folder
    # A record never points outside its own key folder
    assert (base / key_b / rec_b["staged"]).is_dir() and not (base / key_a / rec_b["staged"]).exists()
    # an empty reservation for a third key (its preparation not run): a gap, never A's or B's inputs
    key_c = runprune.reserve(base, portable_code.prep_key(sha, (), ["ninja", "-n"], SPLIT, "d" * 64, "img"))
    with pytest.raises(portable_code.PrepGap, match="record.json is missing"):
        portable_code.collect(key_c, sha, [], ["ninja", "-n"], SPLIT, base)
    with pytest.raises(portable_code.PrepGap, match="for another submission"):
        portable_code.collect(key_a, sha, [], ["make"], SPLIT, base)  # A's record under B's command
    # runprune deletes A (old, not a tip, not active); B keeps a complete closure through its own link
    pm = tmp_path / "permute"
    pm.mkdir()
    old = time.time() - 4 * runprune.DAY
    for entry in [*(base / key_a).rglob("*"), base / key_a]:
        os.utime(entry, (old, old), follow_symlinks=False)
    os.utime(base / key_b / "record.json", None)
    runprune.prune(base, pm, [], ["b" * 40], time.time(), days=2, apply=True)
    assert not (base / key_a).exists() and (base / key_b).is_dir()
    staged, _digest, tools, rec = portable_code.collect(key_b, sha, [], ["make"], SPLIT, base)
    assert rec == rec_b and portable_code.sha256_file(tools / "tools.tar") == rec_b["tools_sha256"]


# --- 3. a change that flips only an executable bit ----------------------------------------------------------------------
def test_executable_bit_only_commit_is_a_new_key_and_a_new_staging(tmp_path, monkeypatch, closure):
    """A commit that only flips a file's mode is another revision: another key and another staged folder, not a hit."""
    repo, sha = repo_at(tmp_path)
    (repo / "tool.sh").write_text("echo hi\n")
    git(repo, "add", "tool.sh")
    git(repo, "commit", "-qm", "644")
    sha_644 = git(repo, "rev-parse", "HEAD")
    (repo / "tool.sh").chmod(0o755)
    git(repo, "commit", "-qam", "755")
    sha_755 = git(repo, "rev-parse", "HEAD")
    assert git(repo, "diff", "--name-only", sha_644, sha_755) == "tool.sh" and sha_644 != sha_755
    base = tmp_path / "prep-base"
    key_644, rec_644 = real_prep(repo, sha_644, ["ninja"], base)
    key_755, rec_755 = real_prep(repo, sha_755, ["ninja"], base)
    assert key_644 != key_755 and rec_644["digest"] != rec_755["digest"]
    manifest = json.loads((base / key_755 / rec_755["staged"] / "manifest.json").read_text())
    assert manifest["rev"] == sha_755


@pytest.mark.xfail(strict=True, raises=AssertionError, reason=(
    "BUG (current code): portable_code.fingerprint() keys the cached tool closure on path, size and mtime only, while "
    "write_tar() archives the mode from os.access(X_OK); chmod changes neither size nor mtime, so a warm tool_closure() in "
    "the same cache returns the old tools.tar (wrong member mode, a different content hash than a cold build). Same fault "
    "as toollayers1 review :3. Exposure today: a rerun in the same key folder (--rerun-failed) whose sources changed mode "
    "only. Fix: a follow-up row (put the X_OK decision into fingerprint())."))
def test_executable_bit_only_tool_change_rebuilds_the_cached_closure(tmp_path, closure):
    repo, _sha = repo_at(tmp_path)
    cache = tmp_path / "cache"
    (closure / "ninja").chmod(0o644)
    _folder, cold_644, _ = portable_code.tool_closure(repo, cache)
    stamp = (closure / "ninja").stat().st_mtime_ns
    (closure / "ninja").chmod(0o755)
    assert (closure / "ninja").stat().st_mtime_ns == stamp           # chmod alone: same size, same mtime
    warm, warm_sha, _ = portable_code.tool_closure(repo, cache)
    _cold, cold_755, _ = portable_code.tool_closure(repo, tmp_path / "fresh-cache")
    assert cold_755 != cold_644                                       # the mode is part of the closure's content
    assert tar_modes(warm / "tools.tar")["bin/ninja"] == 0o755
    assert warm_sha == cold_755


# --- 4. a preparation folder with no record.json -------------------------------------------------------------------------
def test_prep_folder_without_record_fails_closed_then_a_rerun_completes_it(tmp_path, monkeypatch, closure):
    """A preparation killed before its record leaves its key folder without record.json, with the temporaries of the
    killed steps (a staging and a closure temporary, share_tools' link half-way): the host submits nothing from it (the
    finished-but-empty host case is test_gate_portable's), runprune keeps it while fresh, the same key is reserved again (no
    rename), and a rerun in that folder (--rerun-failed) writes a complete record the host can collect."""
    repo, sha = repo_at(tmp_path)
    base = tmp_path / "prep-base"
    key, rec = real_prep(repo, sha, ["ninja"], base)
    out = base / key
    (out / "record.json").unlink()                                   # killed before its record ...
    (out / ".code-killed").mkdir()                                   # ... a staging temporary (mkdtemp, never renamed)
    (out / ".code-killed" / "repo.bundle").write_bytes(b"partial")
    (out / ".code-tools-killed").mkdir()                             # ... a closure temporary
    os.link(out / rec["tools"] / "tools.tar", out / rec["tools"] / ".tools.tar-link")   # ... share_tools between link and replace
    with pytest.raises(portable_code.PrepGap, match="record.json is missing"):
        portable_code.collect(key, sha, [], ["ninja"], SPLIT, base)
    pm = tmp_path / "permute"
    pm.mkdir()
    assert out not in runprune.plan(base, pm, [], ["b" * 40], int((time.time() - runprune.DAY) * 1e9))
    assert runprune.reserve(base, key) == key
    again = portable_code.prepare(key, sha, [], ["ninja"], "/x/" + SPLIT, "d" * 64, "split", out, root=repo)
    assert again == rec
    staged, _digest, tools, got = portable_code.collect(key, sha, [], ["ninja"], SPLIT, base)
    assert got == rec and (staged / "repo.bundle").is_file()
    assert portable_code.sha256_file(tools / "tools.tar") == rec["tools_sha256"]


# --- 5. a recipe-key change -----------------------------------------------------------------------------------------------
@pytest.mark.parametrize("change", ["image", "format", "snapshot digest"])
def test_recipe_key_change_is_a_fresh_preparation_not_a_stale_hit(tmp_path, monkeypatch, capsys, change):
    """A finished preparation for the old recipe (image tag, PREP_FORMAT, snapshot digest) is never reused once the recipe
    changes: run.py submits a new key, and while that new preparation has written nothing the host submits nothing (never
    the old folder's inputs)."""
    keys = {}
    calls, snap = fake_host(tmp_path, monkeypatch, keys=keys)
    base = tmp_path / "prep-base"
    old_key, old_staged, _tools, _rec = prepared(base)
    assert runner.main(CODE_ARGV) == 0 and str(old_staged) in calls[-1]
    if change == "image":
        monkeypatch.setattr(runner, "image_tag", lambda: "localhost/mml-job:" + "9" * 16)
    elif change == "format":
        monkeypatch.setattr(portable_code, "PREP_FORMAT", portable_code.PREP_FORMAT + 1)
    else:
        monkeypatch.setattr(runner.codesnap, "resolve", lambda sha, root: (snap, "e" * 64, "split"))
    del calls[:]
    assert runner.main(CODE_ARGV) == 2
    prep = calls[0]
    new_key = prep[prep.index("--key") + 1]
    assert new_key != old_key and sorted(keys) == sorted([old_key, new_key])
    assert prep[prep.index("--out") + 1] == str(base / new_key)
    assert not any("--portable" in c for c in calls)
    assert f"MJS GAP: portable code preparation {new_key}: its record" in capsys.readouterr().err


# --- 6. a checkout moved after the verdicts were staged -----------------------------------------------------------------
def staged_verdicts(tmp_path, monkeypatch):
    """run.py's finisher publishes REV's reviewer verdicts beside the prepared inputs and names them by a relative
    MML_VERDICTS; returns (review path, the --input verdicts folder, the MML_VERDICTS value)."""
    repo = tmp_path / "source"
    review = tmp_path / "team" / "one-review.md"
    review.parent.mkdir()
    review.write_bytes(b"APPROVE")
    (repo / "config").mkdir(parents=True)
    (repo / "config/lint_accepted.yaml").write_text(f'- id: "one"\n  review: "{review}"\n')
    sha = tiny_repo(repo)
    calls, snap = fake_host(tmp_path, monkeypatch)
    monkeypatch.setattr(runner.verdicts, "REVIEW_DIR", review.parent, raising=False)
    key, _, _, _ = prepared(tmp_path / "prep-base", sha)
    monkeypatch.setattr(runner, "ROOT", repo)
    pending = dict(sha=sha, opts=[], command=["bash", "-c", "ninja"], refs=[], folder=str(snap), kind="split", key=key,
                   job="prep")
    assert runner.code_portable_finish(pending) == 0
    args = calls[-1]
    value = [a for a in args if a.startswith("MML_VERDICTS=")][0].split("=", 1)[1]
    folder = [Path(args[i + 1]) for i, a in enumerate(args) if a == "--input" and Path(args[i + 1]).name.startswith("verdicts-")]
    assert len(folder) == 1 and not os.path.isabs(value)
    shutil.move(str(repo), str(tmp_path / "source-moved"))          # the host checkout moves after staging
    review.unlink()                                                  # the job never sees the host's .team
    return review, folder[0], value


def job_resolves(tmp_path, monkeypatch, review, verdicts_input, value, checkout):
    """MJS copies the inputs into the job folder; the entry makes MML_VERDICTS absolute against the CHECKOUT the command
    runs in, and a tool started with another cwd resolves the review from the job's copy."""
    job = tmp_path / "elsewhere" / "job"
    job.mkdir(parents=True)
    shutil.copytree(verdicts_input, job / verdicts_input.name)
    checkout = checkout(job)
    checkout.mkdir(parents=True)
    monkeypatch.setenv("MML_VERDICTS", value)
    portable_code_entry.absolute_verdicts(checkout)
    monkeypatch.chdir(tmp_path)
    manifest = Path(os.environ["MML_VERDICTS"])
    assert manifest.is_file() and job in manifest.parents
    found = runner.verdicts.resolve(str(review))
    assert found is not None and job in found.parents and found.read_bytes() == b"APPROVE"


def test_moved_host_checkout_after_staging_verdicts_still_resolves(tmp_path, monkeypatch):
    """The checkout layout portable_code_entry.sh uses today (JOB/code-work/repo), the host checkout moved after staging."""
    review, folder, value = staged_verdicts(tmp_path, monkeypatch)
    job_resolves(tmp_path, monkeypatch, review, folder, value, lambda job: job / "code-work" / "repo")


@pytest.mark.xfail(strict=True, raises=AssertionError, reason=(
    "LATENT BUG (current code): portable_code_entry.absolute_verdicts() resolves run.py's relative MML_VERDICTS "
    "(../../verdicts-<hash>/...) against the command's checkout, not the job folder the inputs were copied into, so a "
    "checkout moved outside JOB/code-work/repo (a scratch work folder, the scratchwork1 route; review :5) names a manifest "
    "that does not exist. Harmless while portable_code_entry.sh keeps code-work inside the job folder. Fix: a follow-up "
    "row (resolve against the job folder, or pass an absolute path from entry.sh)."))
def test_checkout_moved_outside_the_job_folder_still_resolves_verdicts(tmp_path, monkeypatch):
    review, folder, value = staged_verdicts(tmp_path, monkeypatch)
    job_resolves(tmp_path, monkeypatch, review, folder, value, lambda job: tmp_path / "scratch" / "work" / "repo")
