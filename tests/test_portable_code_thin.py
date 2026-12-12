"""m7-thinbundle1: the portable code half's repo bundle is THIN over a content-named base folder (MJS F73).

A real git repository with an integration branch over two UTC days, a lane branch and another lane's tip. stage() writes
`code-base-<sha256 of base.bundle>/` once and a thin `repo.bundle` (`^BASE`); the job's clone (portable_code_entry.clone)
fetches the base first and reproduces REV and every tip; a missing base is an `MJS GAP:` (exit 2), a corrupt or wrong one an
error; a second stage at another REV with the same base reuses the base folder untouched (same inode and mtime), in the same
key folder or, by hard link, from another key folder; a manifest without a base still clones from the full bundle; no
complete content-named folder is ever rewritten. Invented commits only (no game data)."""
import json
import os
from pathlib import Path
import subprocess
import sys

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools" / "mjs"))
import portable_code  # noqa: E402
import portable_code_entry  # noqa: E402
import run as runner  # noqa: E402

DAY = 86400
T0 = 1_796_000_000 - 1_796_000_000 % DAY  # 00:00 UTC of an invented day
SPLIT = "split-" + "c" * 64


def git(repo, *args, when=None):
    env = {k: v for k, v in os.environ.items() if not k.startswith("GIT_")}
    env.update(GIT_AUTHOR_NAME="t", GIT_AUTHOR_EMAIL="t@t", GIT_COMMITTER_NAME="t", GIT_COMMITTER_EMAIL="t@t",
               GIT_CONFIG_NOSYSTEM="1", HOME=str(repo.parent))
    if when is not None:
        env.update(GIT_AUTHOR_DATE=f"@{when} +0000", GIT_COMMITTER_DATE=f"@{when} +0000")
    return subprocess.run(["git", "-c", "core.hooksPath=/dev/null", "-c", "init.defaultBranch=main", *args], cwd=repo,
                          env=env, check=True, capture_output=True, text=True).stdout.strip()


def commit(repo, name, when, body=None):
    (repo / name).write_text(body or (name * 50 + "\n"))
    git(repo, "add", "-A")
    git(repo, "commit", "-qm", name, when=when)
    return git(repo, "rev-parse", "HEAD")


@pytest.fixture
def repo(tmp_path):
    """integration `main`: i1, i2 on day 0, i3, i4 on day 1; lane `lane6` from i4 with two commits; another lane's tip from
    i3 (o1) and an old tip i1 (an ancestor of the base). Returns (repo, names)."""
    r = tmp_path / "repo"
    r.mkdir()
    git(r, "init", "-q")
    for name in portable_code.ENTRY_FILES:
        (r / name).parent.mkdir(parents=True, exist_ok=True)
        (r / name).write_text("# " + name + "\n")
    c = {"i1": commit(r, "i1", T0 + 3600), "i2": commit(r, "i2", T0 + 7200),
         "i3": commit(r, "i3", T0 + DAY + 3600), "i4": commit(r, "i4", T0 + DAY + 7200)}
    git(r, "checkout", "-qb", "other", c["i3"])
    c["o1"] = commit(r, "o1", T0 + DAY + 5000)
    git(r, "checkout", "-qb", "lane6", c["i4"])
    c["l1"] = commit(r, "l1", T0 + DAY + 9000)
    c["l2"] = commit(r, "l2", T0 + DAY + 9500)
    git(r, "checkout", "-q", "main")
    return r, c


@pytest.fixture
def closure(monkeypatch, tmp_path):
    src = tmp_path / "toolsrc"
    src.mkdir()
    (src / "ninja").write_bytes(b"n" * 100)
    monkeypatch.setattr(portable_code, "tool_sources", lambda root: {"bin/ninja": src / "ninja"})
    monkeypatch.setattr(portable_code, "close_libraries", lambda files: (2, 17))
    monkeypatch.setattr(portable_code, "check_layout", lambda shas, root: None)


def stage(r, rev, cache, base, refs=(), share=None):
    return portable_code.stage(rev, ["ninja"], "/x/" + SPLIT, "d" * 64, "split", list(refs), r, cache, base=base, share=share)


def job_clone(tmp_path, staged, name="job"):
    """The job's clone (portable_code_entry.base_bundle + clone) in a folder that holds only what MJS would copy."""
    manifest = json.loads((staged / "manifest.json").read_text())
    based = portable_code_entry.base_bundle(staged, manifest)
    root = tmp_path / name
    portable_code_entry.clone(root, staged, manifest, based)
    return root, manifest


def test_base_rule_is_the_last_integration_commit_before_the_merge_base_day(repo):
    r, c = repo
    # lane6's merge-base with main is i4 (day 1): the base is the last first-parent commit before day 1, i2
    assert portable_code.base_commit(c["l2"], r, "main") == c["i2"]
    assert portable_code.base_commit(c["o1"], r, "main") == c["i2"]       # another lane, same day: the same base
    assert portable_code.base_commit(c["i2"], r, "main") is None          # nothing before day 0: a full bundle
    assert portable_code.base_commit(c["l2"], r, "no-such-branch") is None


def test_thin_bundle_and_base_reproduce_rev_and_every_tip(repo, tmp_path, closure):
    """Fails at BASE: stage() took no base (the bundle was full and no code-base folder existed)."""
    r, c = repo
    cache = tmp_path / "key1"
    cache.mkdir()
    staged, digest, _tools, _sha = stage(r, c["l2"], cache, c["i2"], refs=[c["o1"], c["i1"]])
    manifest = json.loads((staged / "manifest.json").read_text())
    based = cache / manifest["base"]["folder"]
    assert manifest["base"] == {"folder": based.name, "commit": c["i2"],
                                "bundle_sha256": portable_code.sha256((based / "base.bundle").read_bytes())}
    assert based.name == "code-base-" + portable_code.sha256((based / "base.bundle").read_bytes())
    # the thin bundle needs the base and carries only what it lacks
    verify = subprocess.run(["git", "bundle", "verify", str(staged / "repo.bundle")], cwd=r, capture_output=True, text=True)
    assert c["i2"] in verify.stdout + verify.stderr
    alone = tmp_path / "alone"                     # without the base the thin bundle cannot be fetched
    git(tmp_path, "init", "-q", str(alone))
    lacks = subprocess.run(["git", "fetch", "-q", str(staged / "repo.bundle"), "+refs/mjs-portable/*:refs/mjs-portable/*"],
                           cwd=alone, capture_output=True, text=True)
    assert lacks.returncode != 0 and "prerequisite" in lacks.stderr
    # the folder's name is its content: SHA256SUMS lists every file, repo.bundle included
    sums = (staged / "SHA256SUMS").read_text()
    assert digest == portable_code.sha256(sums.encode()) and staged.name == "code-" + digest
    assert {line.split("  ")[1] for line in sums.splitlines()} == {p.name for p in staged.iterdir()} - {"SHA256SUMS"}
    root, _ = job_clone(tmp_path, staged)
    assert git(root, "rev-parse", "HEAD") == c["l2"]
    for tip in (c["o1"], c["i1"], c["i2"], c["l1"]):
        git(root, "cat-file", "-e", tip + "^{commit}")
    assert git(root, "rev-parse", "refs/mjs-base/base") == c["i2"]


def test_manifest_without_base_still_clones_from_the_full_bundle(repo, tmp_path, closure):
    r, c = repo
    cache = tmp_path / "key1"
    cache.mkdir()
    staged, *_ = stage(r, c["l2"], cache, None, refs=[c["o1"]])
    assert "base" not in json.loads((staged / "manifest.json").read_text())
    assert not list(cache.glob("code-base-*"))
    root, _ = job_clone(tmp_path, staged)
    assert git(root, "rev-parse", "HEAD") == c["l2"]
    git(root, "cat-file", "-e", c["o1"] + "^{commit}")


def test_missing_base_is_an_mjs_gap_and_corrupt_or_wrong_base_fails(repo, tmp_path, closure, monkeypatch, capsys):
    r, c = repo
    cache = tmp_path / "key1"
    cache.mkdir()
    staged, *_ = stage(r, c["l2"], cache, c["i2"])
    manifest = json.loads((staged / "manifest.json").read_text())
    based = cache / manifest["base"]["folder"]
    job = tmp_path / "jobdir"                      # the job's own folder: only what MJS copied, the base left out
    job.mkdir()
    subprocess.run(["cp", "-a", str(staged), str(job)], check=True)
    with pytest.raises(portable_code_entry.Gap, match="MJS GAP: .* base code-base-.* missing"):
        portable_code_entry.base_bundle(job / staged.name, manifest)
    # through main(): the gap line and exit 2 before anything runs (never a PASS)
    with monkeypatch.context() as m:
        m.setattr(portable_code_entry, "run", lambda *a, **k: pytest.fail("ran past a missing base"))
        assert portable_code_entry.main([str(job / staged.name), str(tmp_path / SPLIT), str(tmp_path / "w"), "ninja"]) == 2
    assert "MJS GAP: portable code half: thin bundle base" in capsys.readouterr().err
    # corrupt: the bytes no longer hash to the folder name
    bad = job / based.name
    bad.mkdir()
    (bad / "base.bundle").write_bytes((based / "base.bundle").read_bytes()[:-10])
    with pytest.raises(ValueError, match="does not hash to its folder name"):
        portable_code_entry.base_bundle(job / staged.name, manifest)
    # wrong: a valid base folder of ANOTHER commit (i1) named in the manifest: the thin bundle's prerequisite is missing
    other = tmp_path / "key0"
    other.mkdir()
    wrong = portable_code.base_folder(c["i1"], other, None, r)
    wrong_manifest = {**manifest, "base": {"folder": wrong.name, "commit": c["i1"],
                                           "bundle_sha256": wrong.name[len("code-base-"):]}}
    (bad / "base.bundle").unlink()
    bad.rmdir()
    subprocess.run(["cp", "-a", str(wrong), str(job)], check=True)
    based_wrong = portable_code_entry.base_bundle(job / staged.name, wrong_manifest)
    with pytest.raises(ValueError, match="does not apply over base"):
        portable_code_entry.clone(tmp_path / "clone-wrong", job / staged.name, wrong_manifest, based_wrong)
    # a malformed manifest entry is an error too
    with pytest.raises(ValueError, match="no valid base folder"):
        portable_code_entry.base_bundle(staged, {**manifest, "base": {"folder": "code-base-x", "commit": c["i2"]}})


def test_second_stage_with_the_same_base_reuses_the_base_folder_untouched(repo, tmp_path, closure):
    r, c = repo
    cache = tmp_path / "key1"
    cache.mkdir()
    first, *_ = stage(r, c["l1"], cache, c["i2"])
    based = cache / json.loads((first / "manifest.json").read_text())["base"]["folder"]
    before = {p.name: (p.stat().st_ino, p.stat().st_mtime_ns) for p in [based, *based.iterdir()]}
    second, *_ = stage(r, c["l2"], cache, c["i2"], refs=[c["o1"]])
    assert second != first
    assert json.loads((second / "manifest.json").read_text())["base"]["folder"] == based.name
    assert {p.name: (p.stat().st_ino, p.stat().st_mtime_ns) for p in [based, *based.iterdir()]} == before
    assert len(list(cache.glob("code-base-*"))) == 1
    # another key folder under the same preparation base: hard links to the same bytes, the original untouched
    key2 = tmp_path / "key2"
    key2.mkdir()
    third, *_ = stage(r, c["l2"], key2, c["i2"], share=tmp_path)
    linked = key2 / based.name
    assert json.loads((third / "manifest.json").read_text())["base"]["folder"] == based.name
    assert (linked / "base.bundle").stat().st_ino == (based / "base.bundle").stat().st_ino
    assert {p.name: (p.stat().st_ino, p.stat().st_mtime_ns) for p in [based, *based.iterdir()]} == before
    assert not [p for p in key2.iterdir() if p.name.startswith(".")]
    root, _ = job_clone(tmp_path, third)
    assert git(root, "rev-parse", "HEAD") == c["l2"]


def test_a_complete_content_named_folder_is_never_rewritten(repo, tmp_path, closure):
    r, c = repo
    cache = tmp_path / "key1"
    cache.mkdir()
    staged, digest, tools, _ = stage(r, c["l2"], cache, c["i2"])
    state = {str(p): (p.stat().st_ino, p.stat().st_mtime_ns) for p in cache.rglob("*")}
    again = stage(r, c["l2"], cache, c["i2"])                        # the same submission (a rerun of the same key)
    assert again[:2] == (staged, digest)
    assert {str(p): (p.stat().st_ino, p.stat().st_mtime_ns) for p in cache.rglob("*")} == state
    # the closure is linked to an identical one of another key folder BEFORE it gets its name
    key2 = tmp_path / "key2"
    key2.mkdir()
    _staged2, _d2, tools2, _ = stage(r, c["l2"], key2, c["i2"], share=tmp_path)
    assert tools2.name == tools.name and (tools2 / "tools.tar").stat().st_ino == (tools / "tools.tar").stat().st_ino
    assert {str(p): (p.stat().st_ino, p.stat().st_mtime_ns) for p in cache.rglob("*")} == state


def test_a_base_that_is_not_an_ancestor_is_refused(repo, tmp_path, closure):
    r, c = repo
    with pytest.raises(ValueError, match="not a strict ancestor"):
        stage(r, c["i2"], tmp_path, c["l2"])
    with pytest.raises(ValueError, match="not a strict ancestor"):
        stage(r, c["l2"], tmp_path, c["l2"])


def test_prepare_records_the_base_and_collect_and_submit_name_it(repo, tmp_path, closure, monkeypatch):
    r, c = repo
    base = tmp_path / "prep-base"
    key = portable_code.prep_key(c["l2"], [], ["ninja"], SPLIT, "d" * 64, "img", c["i2"])
    assert key != portable_code.prep_key(c["l2"], [], ["ninja"], SPLIT, "d" * 64, "img")     # the base is in the key
    out = portable_code.out_dir(key, base)
    out.mkdir(parents=True)
    rec = portable_code.prepare(key, c["l2"], [], ["ninja"], "/x/" + SPLIT, "d" * 64, "split", out, root=r, base=c["i2"])
    assert rec["base_commit"] == c["i2"] and portable_code.BASE.fullmatch(rec["base"])
    assert rec["base_size"] == portable_code.total_size(out / rec["base"])
    staged, _digest, _tools, got = portable_code.collect(key, c["l2"], [], ["ninja"], SPLIT, base)
    assert got == rec and portable_code.extra_inputs(staged, rec) == [out / rec["base"]]     # no submodules here
    (out / rec["base"] / "base.json").unlink()
    with pytest.raises(portable_code.PrepGap, match="thin bundle base"):
        portable_code.collect(key, c["l2"], [], ["ninja"], SPLIT, base)
    cmd = portable_code.prep_command(key, c["l2"], [], SPLIT, "d" * 64, "split", ["ninja"], base_rev=c["i2"])
    assert cmd[cmd.index("--base") + 1] == c["i2"]
    assert "--base" not in portable_code.prep_command(key, c["l2"], [], SPLIT, "d" * 64, "split", ["ninja"])


def test_submission_adds_the_base_folder_as_an_input(tmp_path, monkeypatch):
    """run.py: the portable job gets the base folder as a fourth --input; the job argv is unchanged (commit-gate allowlist)."""
    R, B = "a" * 40, "b" * 40
    snap = tmp_path / "snapshots" / SPLIT
    snap.mkdir(parents=True)
    monkeypatch.setenv("MML_CODEPREP_DIR", str(tmp_path / "prep-base"))
    monkeypatch.setattr(runner, "git", lambda *a, **kw: a[-1].split("^")[0] if a[0] == "rev-parse" else "")
    monkeypatch.setattr(runner.codesnap, "resolve", lambda sha, root: (snap, "d" * 64, "split"))
    monkeypatch.setattr(runner.subprocess, "check_output", lambda *a, **kw: (ROOT / "requirements.txt").read_bytes())
    monkeypatch.setattr(runner, "publish_all", lambda items, ref, audit=True: 0)
    monkeypatch.setattr(runner, "submodules", lambda *a: iter(()))
    monkeypatch.setattr(runner, "record_submission", lambda *a: None)
    monkeypatch.setattr(portable_code, "base_commit", lambda sha, root: B)
    command = ["bash", "-c", "ninja"]
    key = portable_code.prep_key(R, [], command, snap, "d" * 64, runner.image_tag(), B)
    out = tmp_path / "prep-base" / key
    sums = b"0" * 64 + b"  manifest.json\n"
    staged = out / ("code-" + portable_code.sha256(sums))
    tools = out / ("code-tools-" + "f" * 64)
    based = out / ("code-base-" + "e" * 64)
    subsums = b"1" * 64 + b"  subs.json\n"
    subbed = out / ("code-subs-" + portable_code.sha256(subsums))
    for folder in (staged, tools, based, subbed):
        folder.mkdir(parents=True)
    (staged / "SHA256SUMS").write_bytes(sums)
    for name in ("manifest.json", "repo.bundle"):
        (staged / name).write_bytes(b"x")
    (tools / "tools.tar").write_bytes(b"t" * 10)
    (based / "base.bundle").write_bytes(b"b" * 7)
    (based / "base.json").write_bytes(b"{}")
    (subbed / "SHA256SUMS").write_bytes(subsums)
    (out / "record.json").write_text(json.dumps({
        "format": portable_code.PREP_FORMAT, "key": key, "rev": R, "refs": [], "command": command, "snapshot": SPLIT,
        "staged": staged.name, "digest": staged.name[5:], "tools": tools.name, "tools_sha256": "f" * 64, "tools_size": 10,
        "staged_size": 2, "base": based.name, "base_commit": B, "base_size": 9, "subs": subbed.name,
        "subs_size": len(subsums)}))
    calls = []

    def run(args, **kw):
        calls.append(list(args))
        if args[:2] == ["mjs", "wait"]:
            return subprocess.CompletedProcess(args, 0)
        return subprocess.CompletedProcess(args, 0, stdout="261211-000000-abcdef\n")
    monkeypatch.setattr(runner.subprocess, "run", run)
    assert runner.main([R, "--code-portable", "-d", "-c", "4", "-m", "8G", "-t", "1h", "--key", "k1", "--", *command]) == 0
    prep, _wait, args = calls
    assert prep[prep.index("--base") + 1] == B and prep[prep.index("--key") + 1] == key
    head = args[:args.index("--")]
    assert [head[i + 1] for i, a in enumerate(head) if a == "--input"] == [str(staged), str(based), str(subbed), str(tools),
                                                                                str(snap)]
    job = args[args.index("--") + 1:]
    assert portable_code.parse_argv(job) == (staged.name, staged.name[5:], tools.name, snap.name, command)


@pytest.fixture
def with_sub(repo, tmp_path):
    """REPO with one pinned submodule `tools/dep` (a commit l3 on lane6 adds it; l4 changes only a file)."""
    r, c = repo
    dep = tmp_path / "dep"
    dep.mkdir()
    git(dep, "init", "-q")
    commit(dep, "dep.c", T0 + 100, "int dep;\n")
    git(r, "checkout", "-q", "lane6")
    git(r, "-c", "protocol.file.allow=always", "submodule", "add", "-q", str(dep), "tools/dep")
    git(r, "commit", "-qm", "sub", when=T0 + DAY + 9700)
    c["l3"] = git(r, "rev-parse", "HEAD")
    c["l4"] = commit(r, "l4", T0 + DAY + 9800)
    return r, c


def test_submodule_archives_are_one_content_named_folder_reused_untouched(with_sub, tmp_path, closure, monkeypatch):
    """Fails at BASE: the tars (42 MB at a real tip) were inside every per-job code-<DIGEST>/ folder."""
    r, c = with_sub
    cache = tmp_path / "key1"
    cache.mkdir()
    first, *_ = stage(r, c["l3"], cache, c["i2"])
    manifest = json.loads((first / "manifest.json").read_text())
    subbed = cache / manifest["subs"]["folder"]
    assert portable_code.SUBS.fullmatch(subbed.name) and not list(first.glob("sub-*.tar"))
    assert subbed.name == "code-subs-" + portable_code.sha256((subbed / "SHA256SUMS").read_bytes())
    before = {p.name: (p.stat().st_ino, p.stat().st_mtime_ns) for p in [subbed, *subbed.iterdir()]}
    second, *_ = stage(r, c["l4"], cache, c["i2"])                 # another REV, the same pins: the same folder, untouched
    assert json.loads((second / "manifest.json").read_text())["subs"] == manifest["subs"]
    assert {p.name: (p.stat().st_ino, p.stat().st_mtime_ns) for p in [subbed, *subbed.iterdir()]} == before
    key2 = tmp_path / "key2"
    key2.mkdir()
    third, *_ = stage(r, c["l4"], key2, c["i2"], share=tmp_path)     # another key folder: hard links
    tar = "sub-tools--dep.tar"
    assert (key2 / subbed.name / tar).stat().st_ino == (subbed / tar).stat().st_ino
    # the job re-creates the submodule from that folder (tree id checked)
    for k, v in {"GIT_AUTHOR_NAME": "t", "GIT_AUTHOR_EMAIL": "t@t", "GIT_COMMITTER_NAME": "t", "GIT_COMMITTER_EMAIL": "t@t"}.items():
        monkeypatch.setenv(k, v)
    root, man = job_clone(tmp_path, third)
    portable_code_entry.submodules(root, portable_code_entry.subs_dir(third, man), man["submodules"])
    assert (root / "tools/dep/dep.c").read_text() == "int dep;\n"
    # missing: an MJS GAP; corrupt: an error
    job = tmp_path / "jobdir"
    job.mkdir()
    subprocess.run(["cp", "-a", str(third), str(job)], check=True)
    with pytest.raises(portable_code_entry.Gap, match="MJS GAP: .* submodule archives code-subs-.* missing"):
        portable_code_entry.subs_dir(job / third.name, man)
    subprocess.run(["cp", "-a", str(key2 / subbed.name), str(job)], check=True)
    (job / subbed.name / tar).write_bytes(b"x")
    with pytest.raises(ValueError, match="missing or corrupt"):
        portable_code_entry.subs_dir(job / third.name, man)
