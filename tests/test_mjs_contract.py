"""m7-mjscontract1 (retro 2026-12-13 proposal 1): one fake-MJS contract test for the farm preparation route.

Each case drives the real `tools/mjs/run.py` host side (MJS faked: `mjs run` returns one job per --key, `mjs wait` its exit),
the real `tools/mjs/portable_code.py` preparation (stage, the content-addressed tool layers of `tools/mjs/layers.py`, record,
collect) on a tiny invented repository, and the
real `tools/mjs/runprune.py` reservation, through the shared state two preparation jobs can meet: two keys at once for one
base commit, a folder another key made, an executable-bit-only change, a preparation folder without `record.json`, a recipe
(key input) change and a checkout moved after the verdicts were staged; and the thin bundle's REPOSITORY BASE (m7-thinbundle1,
-fix1, -fix2) across preparation keys: a farm preparation reuses a base another key made (named on its command, an input of
its child), and two overlapping cold preparations submit one canonical base (m7-mjscontract1fix1). No real MJS, no network,
no /mjs path: tmp dirs only. The fixtures of tests/test_gate_portable.py (fake_host, prepared, tiny_repo) and
tests/test_portable_code_thin.py (repo, job_clone) are reused, not copied.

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
from test_portable_code_thin import git as thin_git, job_clone, repo  # noqa: E402,F401 - repo: the thin-base fixture

GIT_ENV = {**os.environ, "GIT_AUTHOR_NAME": "t", "GIT_AUTHOR_EMAIL": "t@t", "GIT_COMMITTER_NAME": "t",
           "GIT_COMMITTER_EMAIL": "t@t"}


def git(repo, *args):
    return subprocess.check_output(["git", "-c", "core.hooksPath=/dev/null", *args], cwd=repo, env=GIT_ENV, text=True).strip()


LAYER_FILES = {"binutils": {"bin/ninja": "ninja", "bin/make": "make"}, "python": {"py/bin/python3": "python3"},
               "venv": {"py/lib/site/x.py": "x.py"}, "psxcc": {"psx/gcc-2.8.1/cc1": "cc1"}}


@pytest.fixture
def pin(tmp_path, monkeypatch):
    source = tmp_path / "dependency"
    git(tmp_path, "init", "-q", source)
    for value in ("old", "new"):
        (source / "value").write_text(value)
        git(source, "add", "value")
        git(source, "commit", "-qm", value)
    share = tmp_path / "share"
    monkeypatch.setattr(runner, "SHARE", share)
    return source, share / "mml-submodules/tool.git", git(source, "rev-parse", "HEAD")


def test_pin_reuse(pin, monkeypatch):
    source, target, sha = pin
    git(source, "clone", "-q", "--bare", source, target)
    git(target, "update-ref", "refs/mjs/legacy", sha)
    before = git(target, "for-each-ref", "--format=%(refname) %(objectname)").splitlines()
    tag = "refs/tags/pin-" + sha
    runner.publish_all([pin], "refs/mjs/one")
    assert git(target, "for-each-ref", "--format=%(refname) %(objectname)").splitlines() == before + [f"{tag} {sha}"]
    git(target, "pack-refs", "--all")
    old = git(source, "rev-parse", "HEAD^")
    runner.publish_all([(source, target, old)], "refs/mjs/two")
    other = target.with_name("other.git")
    runner.publish_all([(source, other, sha)], "refs/mjs/three")
    assert git(other, "rev-parse", tag) == sha
    assert git(target, "rev-parse", "refs/tags/pin-" + old) == old
    real = subprocess.run

    def reads(cmd, **kwargs):
        assert "for-each-ref" in cmd or "rev-list" in cmd or "cat-file" in cmd
        return real(cmd, **kwargs)

    monkeypatch.setattr(subprocess, "run", reads)
    assert runner.publish_all([pin], "refs/mjs/four", audit=False) == 0


@pytest.mark.parametrize("warm", [False, True])
def test_pin_race(pin, monkeypatch, warm):
    from concurrent.futures import ThreadPoolExecutor
    source, target, sha = pin
    if warm:
        git(source, "clone", "-q", "--bare", source, target)
    barrier = threading.Barrier(2, timeout=20)
    original, real, writes = runner.published, subprocess.run, []

    def together(*args):
        ready = original(*args)
        barrier.wait()
        return ready

    def track(cmd, **kwargs):
        if "push" in cmd or "update-ref" in cmd:
            writes.append("push" if "push" in cmd else "update-ref")
        return real(cmd, **kwargs)

    monkeypatch.setattr(runner, "published", together)
    monkeypatch.setattr(subprocess, "run", track)
    with ThreadPoolExecutor(2) as pool:
        assert list(pool.map(lambda n: runner.publish_all([pin], f"refs/mjs/{n}"), range(2))) == [1, 1]
    assert writes == ["update-ref" if warm else "push"]
    assert git(target, "tag") == "pin-" + sha
    assert git(target, "show", f"refs/tags/pin-{sha}:value") == "new"


@pytest.mark.parametrize("incomplete", [False, True])
def test_pin_damaged_ancestor(pin, monkeypatch, incomplete):
    source, target, sha = pin
    git(source, "init", "--bare", "-q", target)
    git(source, "push", "-q", target, "HEAD^:refs/mjs/legacy")
    blob = git(source, "rev-parse", "HEAD^:value")
    (target / "objects" / blob[:2] / blob[2:]).unlink()
    if incomplete:
        real = subprocess.run

        def skip_transfer(cmd, **kwargs):
            if "fetch" in cmd:
                return subprocess.CompletedProcess(cmd, 0)
            return real(cmd, **kwargs)

        monkeypatch.setattr(subprocess, "run", skip_transfer)
        with pytest.raises(subprocess.CalledProcessError):
            runner.publish_all([pin], "refs/mjs/failed")
        assert git(target, "tag") == ""
    else:
        runner.publish_all([pin], "refs/mjs/repaired")
        assert git(target, "show", "refs/tags/pin-" + sha + "^:value") == "old"
        assert git(target, "show", "refs/mjs/legacy:value") == "old"


def test_pin_noncommit(pin):
    source, target, _ = pin
    git(source, "clone", "-q", "--bare", source, target)
    blob = git(source, "rev-parse", "HEAD:value")
    with pytest.raises(ValueError, match="unexpected pin object"):
        runner.publish_all([(source, target, blob)], "refs/mjs/blob")
    assert git(target, "tag") == ""


def test_pin_shallow(pin, tmp_path):
    source, target, sha = pin
    shallow = tmp_path / "shallow"
    git(source, "clone", "-q", "--depth=1", source.as_uri(), shallow)
    runner.publish_all([(shallow, target, sha)], "refs/mjs/shallow")
    assert git(target, "rev-parse", "--is-shallow-repository") == "true"
    assert git(target, "show", f"refs/tags/pin-{sha}:value") == "new"


@pytest.mark.parametrize("damage", ["wrong", "broken", "blob", "tree", "commit", "symbolic"])
def test_pin_damage(pin, damage):
    source, target, sha = pin
    git(source, "clone", "-q", "--bare", "--no-hardlinks", source, target)
    tag = "refs/tags/pin-" + sha
    git(target, "update-ref", tag, "HEAD^" if damage == "wrong" else sha)
    if damage in ("wrong", "broken", "symbolic"):
        if damage == "broken":
            (target / tag).write_text("truncated\n")
        if damage == "symbolic":
            git(target, "symbolic-ref", tag, git(target, "symbolic-ref", "HEAD"))
        before = (target / tag).read_bytes()
        with pytest.raises(ValueError, match="refusing unexpected pin"):
            runner.publish_all([pin], "refs/mjs/bad")
        assert (target / tag).read_bytes() == before
        return
    oid = git(target, "rev-parse", {"blob": "HEAD:value", "tree": "HEAD^{tree}", "commit": "HEAD"}[damage])
    (target / "objects" / oid[:2] / oid[2:]).unlink()
    assert runner.publish_all([pin], "refs/mjs/repair") == 1
    assert git(target, "show", tag + ":value") == "new"
    assert git(target, "rev-parse", tag) == sha


@pytest.mark.parametrize("tagged", [False, True])
@pytest.mark.parametrize("mode", ["empty", "truncated"])
def test_pin_unreadable_object_refused(pin, tagged, mode):
    """A present but unreadable loose object is refused on both untagged and tagged mirrors (m7-pinref20a finding 1)."""
    source, target, sha = pin
    git(source, "clone", "-q", "--bare", "--no-hardlinks", source, target)
    tag = "refs/tags/pin-" + sha
    if tagged:
        git(target, "update-ref", tag, sha)
    blob = git(target, "rev-parse", "HEAD:value")
    obj = target / "objects" / blob[:2] / blob[2:]
    obj.chmod(0o644)
    if mode == "empty":
        obj.write_bytes(b"")
    else:
        raw = obj.read_bytes()
        obj.write_bytes(raw[:max(1, len(raw) // 2)])
    with pytest.raises(subprocess.CalledProcessError):
        runner.publish_all([pin], "refs/mjs/unreadable")
    if not tagged:
        assert git(target, "tag") == ""


def test_pin_body_truncated_blob_refused_before_tagging(pin):
    """A large blob truncated in its body (header intact) is caught by full inflate before creating a tag."""
    source, target, _ = pin
    (source / "large").write_bytes(bytes(range(256)) * 64)
    git(source, "add", "large")
    git(source, "commit", "-qm", "large")
    sha = git(source, "rev-parse", "HEAD")
    git(source, "clone", "-q", "--bare", "--no-hardlinks", source, target)
    blob = git(target, "rev-parse", "HEAD:large")
    obj = target / "objects" / blob[:2] / blob[2:]
    obj.chmod(0o644)
    raw = obj.read_bytes()
    obj.write_bytes(raw[:len(raw) // 2])
    with pytest.raises(subprocess.CalledProcessError):
        runner.publish_all([(source, target, sha)], "refs/mjs/bodycut")
    assert git(target, "tag") == ""


def test_pin_tagged_then_checked_out_blob_body_truncated_refused(pin):
    """A pin tagged first and body-truncated afterwards is refused on the warm path and by the locked path."""
    source, target, _ = pin
    import random
    data = random.Random(1).randbytes(65536)
    (source / "checked_out.bin").write_bytes(data)
    git(source, "add", "checked_out.bin")
    git(source, "commit", "-qm", "checked out blob")
    sha = git(source, "rev-parse", "HEAD")
    assert runner.publish_all([(source, target, sha)], "refs/mjs/warm-init") == 1
    assert runner.publish_all([(source, target, sha)], "refs/mjs/warm-ok") == 0
    blob = git(target, "rev-parse", f"{sha}:checked_out.bin")
    obj = target / "objects" / blob[:2] / blob[2:]
    obj.chmod(0o644)
    raw = obj.read_bytes()
    obj.write_bytes(raw[:-12])
    with pytest.raises(subprocess.CalledProcessError):
        runner.publish_all([(source, target, sha)], "refs/mjs/warm-damaged")


def test_pin_tagged_old_version_blob_body_truncated_warm_vs_locked(pin):
    """Warm path checks history headers only and inflates only checked-out objects; an old-only blob's body is not
    read on the warm path (no job checks out older revisions), while the locked path still refuses it."""
    source, target, _ = pin
    import random
    old_data = random.Random(2).randbytes(65536)
    (source / "old_only.bin").write_bytes(old_data)
    git(source, "add", "old_only.bin")
    git(source, "commit", "-qm", "old version")
    old_sha = git(source, "rev-parse", "HEAD")
    (source / "old_only.bin").unlink()
    (source / "current.txt").write_text("checked out\n")
    git(source, "add", "-A")
    git(source, "commit", "-qm", "current version")
    sha = git(source, "rev-parse", "HEAD")
    assert runner.publish_all([(source, target, sha)], "refs/mjs/old-init") == 1
    old_blob = git(target, "rev-parse", f"{old_sha}:old_only.bin")
    obj = target / "objects" / old_blob[:2] / old_blob[2:]
    obj.chmod(0o644)
    raw = obj.read_bytes()
    obj.write_bytes(raw[:-12])
    # Warm path checks headers for history and inflates only SHA's checkout; no job checks out old_sha.
    assert runner.publish_all([(source, target, sha)], "refs/mjs/old-warm") == 0
    assert git(target, "show", f"refs/tags/pin-{sha}:current.txt") == "checked out"
    # Locked path still inflates full history and refuses the damaged old blob.
    with pytest.raises(subprocess.CalledProcessError):
        runner.publish_pin(source, target, sha, locked=True)


@pytest.mark.parametrize("partial", ["empty_dir", "no_head"])
def test_pin_partial_init_repaired(pin, partial):
    """A mirror folder left without HEAD by a killed git init is re-initialized under the lock (m7-pinref20a finding 2)."""
    source, target, sha = pin
    if partial == "empty_dir":
        target.mkdir(parents=True)
    else:
        git(source, "init", "--bare", "-q", target)
        (target / "HEAD").unlink()
    assert runner.publish_all([pin], "refs/mjs/recover") == 1
    assert git(target, "rev-parse", "refs/tags/pin-" + sha) == sha
    assert git(target, "show", f"refs/tags/pin-{sha}:value") == "new"


@pytest.mark.parametrize("bad", ["HEAD", "abc123", "A" * 40, "a" * 41, ""])
def test_pin_invalid(pin, bad):
    with pytest.raises(ValueError, match="invalid submodule pin"):
        runner.publish_all([(*pin[:2], bad)], "refs/mjs/invalid")


@pytest.mark.parametrize("child", ["init", "for-each-ref", "cat-file", "config", "push", "fetch", "rev-list", "update-ref"])
def test_pin_child_failure(pin, child, monkeypatch):
    source, target, sha = pin
    if child in ("fetch", "update-ref", "rev-list"):
        git(source, "clone", "-q", "--bare", "--no-hardlinks", source, target)
        if child == "fetch":
            git(target, "update-ref", "refs/tags/pin-" + sha, sha)
            blob = git(target, "rev-parse", "HEAD:value")
            (target / "objects" / blob[:2] / blob[2:]).unlink()
    real = subprocess.run

    def fail(cmd, **kwargs):
        if child in cmd:
            return real([sys.executable, "-c", "raise SystemExit(37)"], **kwargs)
        return real(cmd, **kwargs)

    monkeypatch.setattr(subprocess, "run", fail)
    with pytest.raises(subprocess.CalledProcessError) as error:
        runner.publish_all([pin], "refs/mjs/fail")
    assert error.value.returncode == 37


@pytest.fixture
def closure(tmp_path, monkeypatch):
    """The four tool layers' sources (m7-toollayers1: layers.sources, portable_code's former tool_sources split by layer)
    faked as small files (real write_tar, fingerprint, index, cache and cross-key linking); no ldd/objdump scan and no hygiene
    run (check_layout) on the invented repository. Returns the sources folder (`ninja` is in the binutils layer)."""
    src = tmp_path / "toolsrc"
    src.mkdir()
    for files in LAYER_FILES.values():
        for name in files.values():
            (src / name).write_bytes(name.encode() * 20)
    monkeypatch.setattr(portable_code.layers, "sources",
                        lambda layer, root: {arc: src / name for arc, name in LAYER_FILES[layer].items()})
    monkeypatch.setattr(portable_code.layers, "close_libraries", lambda files, provided=(): (2, 17))
    monkeypatch.setattr(portable_code, "check_layout", lambda shas, root: None)
    return src


def layers_whole(folders, rec, out):
    """Every collected layer folder lies in OUT (the key's own folder), is the one the record lists, in layers.CODE_LAYERS
    order, and its layer.tar hashes to its name (layers.verify: the content address the job checks)."""
    assert [f.name for f in folders] == [x["name"] for x in rec["layers"]]
    assert [x["name"].split("-")[1] for x in rec["layers"]] == list(portable_code.layers.CODE_LAYERS)
    for folder in folders:
        assert folder.parent == out
        portable_code.layers.verify(folder)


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
    """Two commands at one revision are two keys; their preparations overlap (both inside a tool layer build at the same
    time, then staging against the same repository: git's temporary bundle refs) and each still ends with its own complete,
    collectable folder (its own layer folders, each matching its content name), and no temporary ref is left behind."""
    repo, sha = repo_at(tmp_path)
    base = tmp_path / "prep-base"
    # The host reserves the two keys one after the other (one submitting process); only the two jobs overlap. A reservation
    # inside the threads made this case time-dependent on an NFS tmp dir (farm run 261213-091002-918159: a blocked flock
    # outlasted the barrier). The generous timeout only bounds a hang.
    barrier = threading.Barrier(2, timeout=300)
    real_write_tar = portable_code.layers.write_tar
    met = set()

    def overlapping(*a, **k):                                        # each job's first layer build waits for the other's
        if threading.get_ident() not in met:
            met.add(threading.get_ident())
            barrier.wait()
        return real_write_tar(*a, **k)
    monkeypatch.setattr(portable_code.layers, "write_tar", overlapping)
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
        staged, _digest, folders, got = portable_code.collect(key, sha, [], command, SPLIT, base)
        assert got == rec and staged.parent == base / key
        layers_whole(folders, rec, base / key)
        assert json.loads((staged / "manifest.json").read_text())["command"] == command
        assert subprocess.run(["git", "bundle", "verify", "-q", str(staged / "repo.bundle")], cwd=repo,
                              capture_output=True).returncode == 0
    assert rec_a["layers"] == rec_b["layers"]                      # one content (name) per layer, each key its own copy or link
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
    """Key B's preparation may hard-link the identical tool layers key A left (layers.cached, a sibling key folder's index),
    but B's record names only B's folders; pruning A afterwards leaves B whole; and a key whose own preparation has not run
    never borrows A's record. (Tool-layer sharing on one host only: the repository base another key made is case 7.)"""
    repo, sha = repo_at(tmp_path)
    base = tmp_path / "prep-base"
    key_a, rec_a = real_prep(repo, sha, ["ninja"], base)
    key_b, rec_b = real_prep(repo, sha, ["make"], base)
    assert rec_a["layers"] == rec_b["layers"]
    for x in rec_a["layers"]:                                        # extra check: the layers A made, linked into B's folder
        tar_a, tar_b = base / key_a / x["name"] / "layer.tar", base / key_b / x["name"] / "layer.tar"
        assert tar_a.stat().st_ino == tar_b.stat().st_ino
    # A record never points outside its own key folder
    assert (base / key_b / rec_b["staged"]).is_dir() and not (base / key_a / rec_b["staged"]).exists()
    # an empty reservation for a third key (its preparation not run): a gap, never A's or B's inputs
    key_c = runprune.reserve(base, portable_code.prep_key(sha, (), ["ninja", "-n"], SPLIT, "d" * 64, "img"))
    with pytest.raises(portable_code.PrepGap, match="record.json is missing"):
        portable_code.collect(key_c, sha, [], ["ninja", "-n"], SPLIT, base)
    with pytest.raises(portable_code.PrepGap, match="for another submission"):
        portable_code.collect(key_a, sha, [], ["make"], SPLIT, base)  # A's record under B's command
    # runprune deletes A (old, not a tip, not active); B keeps complete layers through its own links
    pm = tmp_path / "permute"
    pm.mkdir()
    old = time.time() - 4 * runprune.DAY
    for entry in [*(base / key_a).rglob("*"), base / key_a]:
        os.utime(entry, (old, old), follow_symlinks=False)
    os.utime(base / key_b / "record.json", None)
    runprune.prune(base, pm, [], ["b" * 40], time.time(), days=2, apply=True)
    assert not (base / key_a).exists() and (base / key_b).is_dir()
    staged, _digest, folders, rec = portable_code.collect(key_b, sha, [], ["make"], SPLIT, base)
    assert rec == rec_b
    layers_whole(folders, rec, base / key_b)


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


def test_executable_bit_only_tool_change_rebuilds_the_cached_closure(tmp_path, closure):
    """A tool source whose mode alone changes (chmod: same size, same mtime) is a new layer, never the cached one: the warm
    cache gives the same layer (name = content hash, archived mode 0755) a cold cache builds. mjscontract1 found this a bug
    of portable_code.fingerprint() (xfail); toollayers1's layers.fingerprint()/still_same() key on the executable bit, so
    the case now passes as a plain assertion (m7-mjscontract2)."""
    repo, _sha = repo_at(tmp_path)
    cache = tmp_path / "cache"

    def binutils(cache):
        folder, rec = dict((r["layer"], (f, r)) for f, r in portable_code.layers.code_layers(repo, cache))["binutils"]
        return folder, rec["name"]
    (closure / "ninja").chmod(0o644)
    _folder, cold_644 = binutils(cache)
    stamp = (closure / "ninja").stat().st_mtime_ns
    (closure / "ninja").chmod(0o755)
    assert (closure / "ninja").stat().st_mtime_ns == stamp           # chmod alone: same size, same mtime
    warm, warm_name = binutils(cache)
    _cold, cold_755 = binutils(tmp_path / "fresh-cache")
    assert cold_755 != cold_644                                       # the mode is part of the layer's content
    assert tar_modes(warm / "layer.tar")["bin/ninja"] == 0o755
    assert warm_name == cold_755


# --- 4. a preparation folder with no record.json -------------------------------------------------------------------------
def test_prep_folder_without_record_fails_closed_then_a_rerun_completes_it(tmp_path, monkeypatch, closure):
    """A preparation killed before its record leaves its key folder without record.json, with the temporaries of the
    killed steps (a staging and a layer tar temporary, layers.link_folder's link half-way): the host submits nothing from it (the
    finished-but-empty host case is test_gate_portable's), runprune keeps it while fresh, the same key is reserved again (no
    rename), and a rerun in that folder (--rerun-failed) writes a complete record the host can collect."""
    repo, sha = repo_at(tmp_path)
    base = tmp_path / "prep-base"
    key, rec = real_prep(repo, sha, ["ninja"], base)
    out = base / key
    (out / "record.json").unlink()                                   # killed before its record ...
    (out / ".code-killed").mkdir()                                   # ... a staging temporary (mkdtemp, never renamed)
    (out / ".code-killed" / "repo.bundle").write_bytes(b"partial")
    (out / ".binutils-killed.tar").write_bytes(b"partial")           # ... a layer tar temporary (build_layer's mkstemp)
    first = rec["layers"][0]["name"]                                 # ... link_folder between its link and its rename
    (out / ("." + first[:40] + "-killed")).mkdir()
    os.link(out / first / "layer.tar", out / ("." + first[:40] + "-killed") / "layer.tar")
    with pytest.raises(portable_code.PrepGap, match="record.json is missing"):
        portable_code.collect(key, sha, [], ["ninja"], SPLIT, base)
    pm = tmp_path / "permute"
    pm.mkdir()
    assert out not in runprune.plan(base, pm, [], ["b" * 40], int((time.time() - runprune.DAY) * 1e9))
    assert runprune.reserve(base, key) == key
    again = portable_code.prepare(key, sha, [], ["ninja"], "/x/" + SPLIT, "d" * 64, "split", out, root=repo)
    assert again == rec
    staged, _digest, folders, got = portable_code.collect(key, sha, [], ["ninja"], SPLIT, base)
    assert got == rec and (staged / "repo.bundle").is_file()
    layers_whole(folders, rec, out)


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
    # the image tag hashes ROOT's image inputs, which this tiny repo lacks: keep the real tag the key was made with
    # (m7-dualpath1fix1: FileNotFoundError .../source/tools/mjs/Containerfile in the farm-placed merge tests)
    tag = runner.image_tag()
    monkeypatch.setattr(runner, "image_tag", lambda: tag)
    monkeypatch.setattr(runner, "ROOT", repo)
    command = list(runner.pipeline_command(["bash", "-c", "ninja"]))     # the worker argv run.py records (pipefail)
    pending = dict(sha=sha, opts=[], command=command, refs=[], folder=str(snap), kind="split", key=key,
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


# --- 7. the repository base another preparation key made; 8. overlapping cold preparations --------------------------------
# run.py's host side submits (code_portable_prepare) and finishes (code_portable_finish) each preparation through a fake MJS;
# each preparation job runs the real `portable_code.py prepare` command line it was submitted with, in its OWN isolated job
# folder and its OWN checkout (another clone, other pack bytes: a fresh bundle of the same base commit there has other bytes),
# seeing only its --out folder and the folders its command names (mirrored elsewhere, as MJS mirrors them to the farm); MJS
# copies the --out folder back to the host afterwards.

def checkout(r, dest, compression):
    """An isolated clone of R (the preparation job's checkout) whose packs are written with COMPRESSION."""
    thin_git(r.parent, "clone", "-q", "--no-local", str(r), str(dest))
    for option in ("core.compression", "pack.compression"):
        thin_git(dest, "config", option, str(compression))
    thin_git(dest, "repack", "-qadF")
    return dest


JOB_ROOT = {}


@pytest.fixture
def base_host(tmp_path, monkeypatch, repo, closure):
    """The submitting host with MJS faked (one job per --key, `mjs wait` 0, the child recorded) over the thin-base repository
    (its real base rule on `main`); git, cp and the preparation itself run for real. Returns (repo, commits, home, calls)."""
    r, c = repo
    monkeypatch.setattr(runner, "git", lambda *args: git(r, *args))
    home = tmp_path / "home"                                         # the host's /mjs/runs/mml-codeprep
    monkeypatch.setenv("MML_CODEPREP_DIR", str(home))
    snap = tmp_path / "snapshots" / SPLIT
    snap.mkdir(parents=True)
    monkeypatch.setattr(runner.codesnap, "resolve", lambda sha, root: (snap, "d" * 64, "split"))
    monkeypatch.setattr(portable_code, "base_commit", lambda sha, root=None, integration=None, _real=portable_code.base_commit:
                        _real(sha, r, "main"))
    real_check_output = subprocess.check_output

    def check_output(args, **kw):                                    # REV's committed files, read on the host by `git show`
        if list(args[:2]) == ["git", "show"] and args[-1].endswith((":tools/mjs/portable_code.py", ":requirements.txt")):
            return (ROOT / args[-1].split(":", 1)[1]).read_bytes()
        return real_check_output(args, **kw)
    monkeypatch.setattr(runner.subprocess, "check_output", check_output)
    monkeypatch.setattr(runner, "publish_all", lambda items, ref, audit=True: 0)
    monkeypatch.setattr(runner, "submodules", lambda *a: iter(()))
    monkeypatch.setattr(runner, "record_submission", lambda *a: None)
    monkeypatch.setattr(runner.verdicts, "publish_rev", lambda sha, root, portable_dir=None: (None, []))
    # each preparation job prepares in its own checkout (set per thread by run_prep_job: case 8 runs two jobs at once)
    JOB_ROOT.clear()
    real_prepare = portable_code.prepare
    monkeypatch.setattr(portable_code, "prepare",
                        lambda *a, **kw: real_prepare(*a, **{**kw, "root": JOB_ROOT[threading.get_ident()]}))
    calls, jobs, real_run = [], {}, subprocess.run

    def run(args, **kw):
        if list(args[:2]) == ["mjs", "wait"]:
            calls.append(list(args))
            return subprocess.CompletedProcess(args, 0)
        if list(args[:2]) == ["mjs", "run"]:
            calls.append(list(args))
            key = args[args.index("--key") + 1]
            jobs.setdefault(key, f"261214-00000{len(jobs)}-job{len(jobs):03d}")
            return subprocess.CompletedProcess(args, 0, stdout=jobs[key] + "\n", stderr="")
        return real_run(args, **kw)
    monkeypatch.setattr(runner.subprocess, "run", run)
    return r, c, home, calls


def submitted_prep(calls, key):
    prep, = [a for a in calls if a[:2] == ["mjs", "run"] and "--portable" not in a and a[a.index("--key") + 1] == key]
    entry = prep[prep.index("--") + 1:]
    command = entry[6:]                                              # code_entry's bootstrap: REV SNAPSHOT DIGEST COMMAND
    assert command[:3] == [".venv/bin/python", "tools/mjs/portable_code.py", "prepare"]
    return command[2:]


def run_prep_job(argv, home, farm, source):
    """One preparation job as MJS runs it away from home: ARGV (the submitted `prepare ...` line) in the job's own checkout
    SOURCE, its --out a fresh folder under FARM, a folder named by --base-from mirrored under FARM (a copy: no shared inode);
    afterwards the --out folder is copied back over the host's reserved key folder. Returns the record."""
    argv = list(argv)
    key = argv[argv.index("--key") + 1]
    out = farm / "out" / key
    out.mkdir(parents=True)
    assert Path(argv[argv.index("--out") + 1]) == home / key       # the folder the host reserved
    argv[argv.index("--out") + 1] = str(out)
    if "--base-from" in argv:
        named = Path(argv[argv.index("--base-from") + 1])
        mirror = farm / "mirror" / named.relative_to(home)
        mirror.parent.mkdir(parents=True)
        subprocess.run(["cp", "-r", str(named), str(mirror)], check=True)
        argv[argv.index("--base-from") + 1] = str(mirror)
    JOB_ROOT[threading.get_ident()] = source
    assert portable_code.main(argv) == 0
    assert sorted(p.name for p in (farm / "out").iterdir()) == [key]   # nothing written outside its own --out
    subprocess.run(["cp", "-a", str(out) + "/.", str(home / key)], check=True)
    return json.loads((home / key / "record.json").read_text())


def child_of(calls, pending):
    # the staged stage (first --input) lies in the key's own folder; a base input may lie in another key's
    children = [a for a in calls if "--portable" in a and inputs_of(a)[0].parent.name == pending["key"]]
    assert children, "no portable child submitted for " + pending["key"]
    return children[-1]


def inputs_of(child):
    return [Path(child[i + 1]) for i, a in enumerate(child) if a == "--input"]


def base_inputs(child):
    return [p for p in inputs_of(child) if portable_code.BASE.fullmatch(p.name)]


def clones_rev(tmp_path, child, name):
    """The child job's clone from only the folders MJS copies (its inputs); returns the HEAD it checks out."""
    job = tmp_path / (name + "-inputs")
    job.mkdir()
    for folder in inputs_of(child):
        subprocess.run(["cp", "-a", str(folder), str(job)], check=True)
    staged = job / inputs_of(child)[0].name
    root, _ = job_clone(tmp_path, staged, name)
    return thin_git(root, "rev-parse", "HEAD")


def test_farm_preparation_reuses_the_base_another_key_made(tmp_path, monkeypatch, base_host):
    """thinbundle1 review :5: key B's farm preparation must see the base key A made. A (cold: no canonical base yet) bundles
    the base, its finisher pins it; B (another command and revision, so another key) is submitted with that folder named on
    its preparation command (--base-from), its isolated job (other pack bytes: its own bundle would differ) records A's base
    name and bytes, and B's child takes the canonical base as an input and clones B's revision from its inputs alone."""
    r, c, home, calls = base_host
    opts = ["-d", "-c", "4", "-m", "8G", "-t", "1h", "--key", "k"]
    assert portable_code.canonical_base(c["i2"]) is None
    pend_a = runner.code_portable_prepare(c["l1"], opts, ["ninja"], [])
    argv_a = submitted_prep(calls, pend_a["key"])
    assert argv_a[argv_a.index("--base") + 1] == c["i2"] and "--base-from" not in argv_a      # cold: the job bundles it
    rec_a = run_prep_job(argv_a, home, tmp_path / "farm-a", checkout(r, tmp_path / "co-a", 9))
    assert runner.code_portable_finish(pend_a) == 0
    won = home / pend_a["key"] / rec_a["base"]
    assert portable_code.canonical_base(c["i2"]) == won and base_inputs(child_of(calls, pend_a)) == [won]
    # B: another key; the existing base is declared on its preparation command
    pend_b = runner.code_portable_prepare(c["l2"], opts, ["make", "check"], [c["o1"]])
    assert pend_b["key"] != pend_a["key"]
    argv_b = submitted_prep(calls, pend_b["key"])
    assert argv_b[argv_b.index("--base") + 1] == c["i2"] and Path(argv_b[argv_b.index("--base-from") + 1]) == won
    co_b = checkout(r, tmp_path / "co-b", 0)
    control = tmp_path / "control"
    control.mkdir()
    assert portable_code.base_folder(c["i2"], control, None, co_b).name != won.name   # B alone would bundle other bytes
    rec_b = run_prep_job(argv_b, home, tmp_path / "farm-b", co_b)
    assert rec_b["base"] == won.name and rec_b["base_commit"] == c["i2"]
    assert runner.code_portable_finish(pend_b) == 0
    child_b = child_of(calls, pend_b)
    base_b, = base_inputs(child_b)                                   # the base is an input of B's child ...
    assert base_b.name == won.name                                   # ... with A's canonical identity ...
    assert (base_b / "base.bundle").read_bytes() == (won / "base.bundle").read_bytes()       # ... and bytes
    assert json.loads((inputs_of(child_b)[0] / "manifest.json").read_text())["base"]["folder"] == won.name
    assert clones_rev(tmp_path, child_b, "clone-b") == c["l2"]


def test_overlapping_cold_preparations_submit_one_canonical_base(tmp_path, monkeypatch, base_host):
    """thinbundle1fix1 review :5: two preparations of different keys submitted before their base commit has a canonical base
    (neither names one) run at once in isolated checkouts with other pack bytes, so each bundles the base itself with other
    bytes; both children still submit the same canonical base identity and bytes, and each clones its own revision."""
    r, c, home, calls = base_host
    opts = ["-d", "-c", "4", "-m", "8G", "-t", "1h", "--key", "k"]
    pending = [runner.code_portable_prepare(rev, opts, command, []) for rev, command in ((c["l1"], ["ninja"]),
                                                                                           (c["l2"], ["make", "check"]))]
    assert pending[0]["key"] != pending[1]["key"]
    argvs = [submitted_prep(calls, p["key"]) for p in pending]
    assert all("--base-from" not in a and a[a.index("--base") + 1] == c["i2"] for a in argvs)
    # both jobs run before either finisher (the overlap); their checkouts write different packs
    barrier = threading.Barrier(2, timeout=300)
    real_base_folder = portable_code.base_folder

    def overlapping(*a, **k):
        barrier.wait()
        return real_base_folder(*a, **k)
    monkeypatch.setattr(portable_code, "base_folder", overlapping)
    sources = [checkout(r, tmp_path / "co-0", 9), checkout(r, tmp_path / "co-1", 0)]
    recs, errors = [None, None], []

    def job(i):
        try:
            recs[i] = run_prep_job(argvs[i], home, tmp_path / f"farm-{i}", sources[i])
        except BaseException as error:  # noqa: BLE001 - reported below
            errors.append(error)
    threads = [threading.Thread(target=job, args=(i,)) for i in (0, 1)]
    for t in threads:
        t.start()
    for t in threads:
        t.join(600)
    assert not errors and all(recs)
    monkeypatch.setattr(portable_code, "base_folder", real_base_folder)
    assert recs[0]["base"] != recs[1]["base"]                        # two cold bundles of one commit, other bytes
    # the finishers run in the order the gate waits (the later one first here)
    assert [runner.code_portable_finish(p) for p in reversed(pending)] == [0, 0]
    children = [child_of(calls, p) for p in pending]
    bases = [base_inputs(ch) for ch in children]
    assert all(len(b) == 1 for b in bases)
    assert bases[0][0].name == bases[1][0].name                      # one canonical base identity ...
    assert (bases[0][0] / "base.bundle").read_bytes() == (bases[1][0] / "base.bundle").read_bytes()   # ... and bytes
    assert portable_code.canonical_base(c["i2"]).name == bases[0][0].name
    manifests = [json.loads((inputs_of(ch)[0] / "manifest.json").read_text())["base"] for ch in children]
    assert manifests[0] == manifests[1] and manifests[0]["folder"] == bases[0][0].name
    assert [clones_rev(tmp_path, ch, f"clone-{i}") for i, ch in enumerate(children)] == [c["l1"], c["l2"]]


# ------------------------------------------------------------------- the kept Vulkan kit (m7-gatevk20a: run.py --vk-kit)

from test_vk_compile import kit as vk_kit_folder  # noqa: E402,F401  (the fixture: a complete stand-in kit folder)


def test_two_publishers_of_one_kept_kit_meet_and_a_job_never_sees_half_a_kit(vk_kit_folder, tmp_path, monkeypatch):
    """The shared state of `run.py --vk-kit`: the store's folder `tools-vkkit-<key>`, which `vk_sdk.py keep` writes and every
    job's staging reads. Two publishers at once: the second finishes inside the first's write. The name exists only as a
    whole checked kit (written beside it, then renamed), the loser removes its own part and takes the winner's."""
    sys.path.insert(0, str(ROOT / "tools" / "pc"))
    import vk_sdk
    entries, dest = vk_kit_folder
    store = tmp_path / "store"
    out = store / vk_sdk.kept_name(entries)
    real, seen = vk_sdk.obtain, []

    def obtain(tool, folder):
        if not seen:                                   # the first publisher is past its `exists` test: the other one runs whole
            seen.append("first")
            assert not out.exists()
            assert vk_sdk.keep(dest, entries, store) == out
            seen.append(vk_sdk.kept_sums(out))
        return real(tool, folder)

    monkeypatch.setattr(vk_sdk, "obtain", obtain)
    assert vk_sdk.keep(dest, entries, store) == out
    assert seen[0] == "first" and vk_sdk.kept_sums(out) == seen[1] == (out / vk_sdk.KEPT_SUMS).read_text()
    assert sorted(p.name for p in store.iterdir()) == [out.name]          # no part of either publisher is left
    vk_sdk.check_kept(out, entries)
    # a part another publisher left behind (killed) is no kit: the name the jobs are given is never it
    (store / (out.name + ".part999")).mkdir()
    assert vk_sdk.kept_in_store(json.dumps({"tools": [dict(e, optional=vk_sdk.GROUP) for e in entries.values()]}), store) == out.name


# ----------------------------------------------------------------- the kept FSR kit (m7-gatevk20afix1: run.py --fsr-kit)

from test_fsr_sdk import ground as fsr_ground  # noqa: E402,F401  (the fixture: a fetched stand-in kit and stand-in compilers)


def test_two_publishers_of_one_kept_fsr_kit_meet_and_a_job_never_sees_half_a_kit(fsr_ground, monkeypatch):
    """The shared state of `run.py --fsr-kit`: the store's folder `tools-fsrkit-<key>` (`fsr_kept.py keep` writes it). The second
    publisher finishes inside the first's copy; the name exists only as a whole checked kit."""
    sys.path.insert(0, str(ROOT / "tools" / "pc"))
    import fsr_kept
    import fsr_sdk
    import vk_sdk
    dest, vk, tmp = fsr_ground
    fsr_sdk.build(dest, vk, fsr_ground.ident, "linux", 4)
    store = tmp / "store"
    out = store / fsr_kept.kept_name(fsr_ground.ident)
    real, seen = fsr_kept.copy, []

    def copy(source, part):
        if not seen:
            seen.append("first")
            assert not out.exists()
            assert fsr_kept.keep(dest, fsr_ground.ident, store) == out
            seen.append(vk_sdk.kept_sums(out))
        return real(source, part)

    monkeypatch.setattr(fsr_kept, "copy", copy)
    assert fsr_kept.keep(dest, fsr_ground.ident, store) == out
    assert vk_sdk.kept_sums(out) == seen[1] == (out / vk_sdk.KEPT_SUMS).read_text()
    assert sorted(p.name for p in store.iterdir()) == [out.name]
    fsr_kept.check_kept(out, fsr_ground.ident)


def test_merge_input_same_digest_and_corrupt_copy(tmp_path):
    import hashlib
    data = b'[["selected",[]]]'
    name = "merge-" + hashlib.sha256(data).hexdigest() + ".json"
    path = tmp_path / name
    with pytest.raises(ValueError):
        runner.merge_input(path)
    path.write_bytes(data)
    from concurrent.futures import ThreadPoolExecutor
    with ThreadPoolExecutor(2) as pool:
        assert list(pool.map(runner.merge_input, [path, path])) == [["--input", str(path)]] * 2
    path.write_bytes(b"[]")
    with pytest.raises(ValueError, match="digest"):
        runner.merge_input(path)
    path.unlink()
    path.symlink_to(tmp_path)
    with pytest.raises(ValueError):
        runner.merge_input(path)
