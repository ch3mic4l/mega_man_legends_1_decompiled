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
    # keep GIT_EXEC_PATH: a portable job's relocated git finds its helper programs only through it
    env = {k: v for k, v in os.environ.items() if not k.startswith("GIT_") or k == "GIT_EXEC_PATH"}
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
    # m7-lane3land1: the closure is the four tool layers (tools/mjs/layers.py), each faked as one small file
    monkeypatch.setattr(portable_code.layers, "sources", lambda layer, root: {f"bin/{layer}": src / "ninja"})
    monkeypatch.setattr(portable_code.layers, "close_libraries", lambda files, provided=(): (2, 17))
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
    staged, digest, _layers = stage(r, c["l2"], cache, c["i2"], refs=[c["o1"], c["i1"]])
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
    staged, digest, tools = stage(r, c["l2"], cache, c["i2"])
    state = {str(p): (p.stat().st_ino, p.stat().st_mtime_ns) for p in cache.rglob("*")}
    again = stage(r, c["l2"], cache, c["i2"])                        # the same submission (a rerun of the same key)
    assert again[:2] == (staged, digest)
    assert {str(p): (p.stat().st_ino, p.stat().st_mtime_ns) for p in cache.rglob("*")} == state
    # each tool layer is linked from an identical one of another key folder (layers.cached), never rebuilt or renamed
    key2 = tmp_path / "key2"
    key2.mkdir()
    _staged2, _d2, tools2 = stage(r, c["l2"], key2, c["i2"], share=tmp_path)
    assert [t.name for t in tools2] == [t.name for t in tools] and len(tools) == 4
    assert all((a / "layer.tar").stat().st_ino == (b / "layer.tar").stat().st_ino for a, b in zip(tools, tools2))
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


NINJA_WORKER = ["bash", "-c", "set -o pipefail\nninja"]


def test_submission_adds_the_base_folder_as_an_input(tmp_path, monkeypatch):
    """run.py: the portable job gets the base folder as a fourth --input; the job argv is unchanged (commit-gate allowlist)."""
    R, B = "a" * 40, "b" * 40
    snap = tmp_path / "snapshots" / SPLIT
    snap.mkdir(parents=True)
    monkeypatch.setenv("MML_CODEPREP_DIR", str(tmp_path / "prep-base"))
    monkeypatch.setattr(runner, "git", lambda *a, **kw: a[-1].split("^")[0] if a[0] == "rev-parse" else "")
    monkeypatch.setattr(runner.codesnap, "resolve", lambda sha, root: (snap, "d" * 64, "split"))
    # `git show REV:FILE`: REV's portable_code.py (run.prepare_options reads which thin-bundle options it takes), else
    # requirements.txt
    monkeypatch.setattr(runner.subprocess, "check_output", lambda args, **kw: (ROOT / (
        "tools/mjs/portable_code.py" if args[-1].endswith(":tools/mjs/portable_code.py") else "requirements.txt")).read_bytes())
    monkeypatch.setattr(runner, "publish_all", lambda items, ref, audit=True: 0)
    monkeypatch.setattr(runner, "submodules", lambda *a: iter(()))
    monkeypatch.setattr(runner, "record_submission", lambda *a: None)
    monkeypatch.setattr(portable_code, "base_commit", lambda sha, root: B)
    command = NINJA_WORKER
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
        # m7-thinbundle1's format 3 (one code-tools closure): a revision before the tool layers, still collected
        "format": 3, "key": key, "rev": R, "refs": [], "command": command, "snapshot": SPLIT,
        "staged": staged.name, "digest": staged.name[5:], "tools": tools.name, "tools_sha256": "f" * 64, "tools_size": 10,
        "staged_size": 2, "base": based.name, "base_commit": B, "base_size": 9, "subs": subbed.name,
        "subs_size": len(subsums)}))
    calls = []
    real_run = subprocess.run

    def run(args, **kw):
        if args[:1] != ["mjs"]:                  # the verdict publication's git reads (mml1-1.0) run for real
            return real_run(args, **kw)
        calls.append(list(args))
        if args[:2] == ["mjs", "wait"]:
            return subprocess.CompletedProcess(args, 0)
        return subprocess.CompletedProcess(args, 0, stdout="261211-000000-abcdef\n")
    monkeypatch.setattr(runner.subprocess, "run", run)
    assert runner.main([R, "--code-portable", "-d", "-c", "4", "-m", "8G", "-t", "1h", "--key", "k1", "--",
                        "bash", "-c", "ninja"]) == 0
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
    # builtins only (clone, add): the portable job's git closure ships bin/git, not the `git submodule` script
    (r / "tools").mkdir(exist_ok=True)
    git(r, "clone", "-q", str(dep), "tools/dep")
    (r / ".gitmodules").write_text(f'[submodule "tools/dep"]\n\tpath = tools/dep\n\turl = {dep}\n')
    git(r, "add", ".gitmodules", "tools/dep")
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


# --- m7-thinbundle1fix1: one canonical base per base commit across preparation environments that cannot see each other ---

def other_clone(r, tmp_path):
    """A second clone of R whose packs are written differently (no compression), as another host's checkout would be: a fresh
    `git bundle` of the same commit there has other bytes, so only a base handed over by name can make both preparations agree."""
    r2 = tmp_path / "farm-clone"
    git(tmp_path, "clone", "-q", "--no-local", str(r), str(r2))
    git(r2, "config", "core.compression", "0")
    git(r2, "config", "pack.compression", "0")
    git(r2, "repack", "-qadF")
    return r2


def test_two_isolated_preparations_end_on_the_same_base_name_and_bytes(repo, tmp_path, closure, monkeypatch):
    """Fails at BASE (m7-thinbundle1 review finding 1): a farm preparation saw only its own --out folder, so it bundled the base
    again (another name, another ~125 MiB upload). Now the host resolves the canonical base folder from its base.json and names
    it on the preparation's command line (--base-from), which MJS mirrors; the job links/copies exactly that folder."""
    r, c = repo
    home = tmp_path / "home"                                   # the submitting host's /mjs/runs/mml-codeprep
    monkeypatch.setenv("MML_CODEPREP_DIR", str(home))
    key_a = portable_code.prep_key(c["l1"], [], ["ninja"], SPLIT, "d" * 64, "img", c["i2"])
    out_a = portable_code.out_dir(key_a)
    out_a.mkdir(parents=True)
    rec_a = portable_code.prepare(key_a, c["l1"], [], ["ninja"], "/x/" + SPLIT, "d" * 64, "split", out_a, root=r, base=c["i2"])
    first = out_a / rec_a["base"]
    # the host side: lightweight metadata only (base.json, names, sizes), one canonical folder, pinned for later submits
    canon = portable_code.canonical_base(c["i2"])
    assert canon == first
    r2 = other_clone(r, tmp_path)
    control = tmp_path / "control"
    control.mkdir()
    assert portable_code.base_folder(c["i2"], control, None, r2).name != first.name   # a fresh bundle there differs
    # the second preparation runs on "the farm": its parent folder holds only its own --out (no sibling to scan) and the one
    # folder its command names, mirrored to another place
    key_b = portable_code.prep_key(c["l2"], [c["o1"]], ["ninja"], SPLIT, "d" * 64, "img", c["i2"])
    cmd = portable_code.prep_command(key_b, c["l2"], [c["o1"]], SPLIT, "d" * 64, "split", ["ninja"], base_rev=c["i2"],
                                     base_from=canon)
    named = Path(cmd[cmd.index("--base-from") + 1])
    assert named == canon and str(named).startswith(str(home) + "/")
    farm = tmp_path / "farm"
    mirror = farm / "mirror" / named.relative_to(home)
    subprocess.run(["mkdir", "-p", str(mirror.parent)], check=True)
    subprocess.run(["cp", "-r", str(named), str(mirror)], check=True)          # a copy: no shared inode with home
    out_b = farm / "out" / key_b
    out_b.mkdir(parents=True)
    argv = cmd[cmd.index("prepare"):]
    argv[argv.index("--out") + 1] = str(out_b)
    argv[argv.index("--base-from") + 1] = str(mirror)
    prepare = portable_code.prepare
    monkeypatch.setattr(portable_code, "prepare", lambda *a, **kw: prepare(*a, root=r2, **kw))
    assert portable_code.main(argv) == 0
    rec_b = json.loads((out_b / "record.json").read_text())
    assert rec_b["base"] == first.name and rec_b["base_commit"] == c["i2"]
    assert (out_b / first.name / "base.bundle").read_bytes() == (first / "base.bundle").read_bytes()
    assert sorted(p.name for p in (farm / "out").iterdir()) == [key_b]
    staged = out_b / rec_b["staged"]
    root, _ = job_clone(tmp_path, staged)
    assert git(root, "rev-parse", "HEAD") == c["l2"]


def test_a_named_base_that_is_missing_or_wrong_fails_the_preparation(repo, tmp_path, closure):
    """An explicitly named canonical base is used or the preparation fails; it never falls back to a fresh bundle silently."""
    r, c = repo
    cache = tmp_path / "key1"
    cache.mkdir()
    good = portable_code.base_folder(c["i2"], cache, None, r)
    other = tmp_path / "key2"
    other.mkdir()
    with pytest.raises(ValueError, match="named base"):
        portable_code.base_folder(c["i2"], other, None, r, known=tmp_path / "nowhere" / good.name)
    with pytest.raises(ValueError, match="named base"):
        portable_code.base_folder(c["i1"], other, None, r, known=good)            # another commit's base
    bad = tmp_path / "bad" / good.name
    subprocess.run(["mkdir", "-p", str(bad.parent)], check=True)
    subprocess.run(["cp", "-r", str(good), str(bad)], check=True)
    with open(bad / "base.bundle", "r+b") as f:
        f.seek(40)
        f.write(b"XXXX")
    with pytest.raises(ValueError, match="named base"):
        portable_code.base_folder(c["i2"], other, None, r, known=bad)
    assert not list(other.iterdir())


def fake_base(folder_parent, commit, body=b"bundle"):
    digest = portable_code.sha256(body)
    folder = folder_parent / ("code-base-" + digest)
    folder.mkdir(parents=True)
    (folder / "base.bundle").write_bytes(body)
    meta = (json.dumps({"commit": commit, "ref": portable_code.BASE_REF, "sha256": digest, "size": len(body)},
                       sort_keys=True) + "\n").encode()
    (folder / "base.json").write_bytes(meta)
    (folder / "SHA256SUMS").write_bytes(f"{portable_code.sha256(meta)}  base.json\n{digest}  base.bundle\n".encode())
    return folder


def test_canonical_base_is_pinned_once_and_first_publication_wins(tmp_path, monkeypatch):
    home = tmp_path / "home"
    monkeypatch.setenv("MML_CODEPREP_DIR", str(home))
    B = "b" * 40
    assert portable_code.canonical_base(B) is None                                   # nothing yet: a fresh bundle
    old = fake_base(home / ("mml-codeprep-" + "1" * 12 + "-" + "1" * 20), B, b"old")
    new = fake_base(home / ("mml-codeprep-" + "2" * 12 + "-" + "2" * 20), B, b"new")
    os.utime(old / "base.json", (T0, T0))
    os.utime(new / "base.json", (T0 + 10, T0 + 10))
    fake_base(home / ("mml-codeprep-" + "3" * 12 + "-" + "3" * 20), "c" * 40, b"other commit")
    assert portable_code.canonical_base(B) == old                                    # the oldest complete one, then pinned
    os.utime(old / "base.json", (T0 + 20, T0 + 20))
    assert portable_code.canonical_base(B) == old                                    # pinned: mtimes no longer matter
    assert portable_code.publish_base(B, new) == old                                 # first publication wins
    (old / "base.bundle").unlink()                                                   # a pinned folder that is gone: re-pinned
    assert portable_code.canonical_base(B) == new
    # serialized first publication: a later finisher with its own base folder gets the pinned one back
    C = "c" * 40
    pinned = portable_code.publish_base(C, home / ("mml-codeprep-" + "3" * 12 + "-" + "3" * 20) / next(
        p.name for p in (home / ("mml-codeprep-" + "3" * 12 + "-" + "3" * 20)).iterdir()))
    late = fake_base(home / ("mml-codeprep-" + "4" * 12 + "-" + "4" * 20), C, b"late")
    assert portable_code.publish_base(C, late) == pinned
    assert portable_code.publish_base(C, tmp_path / "nowhere") == pinned
    assert portable_code.publish_base("d" * 40, late) is None                        # not that commit's base: not published


OPTS = ["-d", "-c", "4", "-m", "8G", "-t", "1h", "--key", "k1"]     # mml1-1.0: a code-half submit needs -c, -m, -t and --key


def test_submission_names_the_canonical_base_on_the_preparation_command(tmp_path, monkeypatch):
    """run.py: with a canonical base for the base commit, the preparation command carries --base-from FOLDER (MJS mirrors that
    one folder to the farm); the key is unchanged (the base commit only)."""
    R, B = "a" * 40, "b" * 40
    home = tmp_path / "prep-base"
    snap = tmp_path / "snapshots" / SPLIT
    snap.mkdir(parents=True)
    monkeypatch.setenv("MML_CODEPREP_DIR", str(home))
    monkeypatch.setattr(runner, "git", lambda *a, **kw: a[-1].split("^")[0] if a[0] == "rev-parse" else "")
    monkeypatch.setattr(runner.codesnap, "resolve", lambda sha, root: (snap, "d" * 64, "split"))
    shown = {"tools/mjs/portable_code.py": (ROOT / "tools/mjs/portable_code.py").read_bytes()}

    def show(args, **kw):
        name = args[-1].split(":", 1)[-1]
        return shown.get(name, (ROOT / "requirements.txt").read_bytes())
    monkeypatch.setattr(runner.subprocess, "check_output", show)
    monkeypatch.setattr(runner, "publish_all", lambda items, ref, audit=True: 0)
    monkeypatch.setattr(runner, "submodules", lambda *a: iter(()))
    monkeypatch.setattr(portable_code, "base_commit", lambda sha, root: B)
    canon = fake_base(home / ("mml-codeprep-" + "1" * 12 + "-" + "1" * 20), B)
    calls = []

    def run(args, **kw):
        calls.append(list(args))
        return subprocess.CompletedProcess(args, 0, stdout="261212-000000-abcdef\n")
    monkeypatch.setattr(runner.subprocess, "run", run)
    pending = runner.code_portable_prepare(R, OPTS, ["bash", "-c", "ninja"], [])
    assert pending["key"] == portable_code.prep_key(R, [], NINJA_WORKER, snap, "d" * 64, runner.image_tag(), B,
                                                    canon)
    assert pending["key"] != portable_code.prep_key(R, [], NINJA_WORKER, snap, "d" * 64, runner.image_tag(), B)
    prep, = calls
    assert prep[prep.index("--base-from") + 1] == str(canon) and prep[prep.index("--base") + 1] == B
    # an older REV whose portable_code.py has no --base-from: the folder is not named (its argparse would fail the job)
    shown["tools/mjs/portable_code.py"] = b'p.add_argument("--base")\n'
    calls.clear()
    runner.code_portable_prepare(R, OPTS, ["bash", "-c", "ninja"], [])
    assert "--base-from" not in calls[0] and calls[0][calls[0].index("--base") + 1] == B
    shown["tools/mjs/portable_code.py"] = (ROOT / "tools/mjs/portable_code.py").read_bytes()
    (canon / "base.bundle").unlink()                                                 # gone: no folder named, a fresh bundle
    (home / "bases" / (B + ".json")).unlink()
    calls.clear()
    runner.code_portable_prepare(R, OPTS, ["bash", "-c", "ninja"], [])
    assert "--base-from" not in calls[0]


def _rev_prepare(tmp_path, body, name):
    """REV's own portable_code.py (BODY) as a module whose prepare() only records its arguments: its main() is the parser the
    preparation job runs."""
    import importlib.util
    path = tmp_path / (name + ".py")
    path.write_bytes(body)
    spec = importlib.util.spec_from_file_location(name, path)
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    seen = []
    module.prepare = lambda *a, **kw: seen.append((a, kw))
    return module, seen


@pytest.mark.parametrize("drop", [("--base", "--base-from"), ("--base-from",), ()])
def test_the_job_command_reaches_the_revisions_own_prepare_parser(tmp_path, monkeypatch, drop):
    """The preparation job's whole command line (run.py's submit argv after `--`: code_entry's bootstrap, its SHA SNAPSHOT DIGEST
    split, then `portable_code.py prepare ...`) parses in REV's OWN prepare parser, also on a REV older than thinbundle1 (no
    --base: 2cc20d53a9, 434ac71e3f) or than this fix round (no --base-from: c1a28a3915). Fails at 198ae00567: --base was named
    unconditionally, the older argparse took it as the start of the trailing command and the job died with `the following
    arguments are required: --snapshot, --snap-digest, --snap-kind` (MJS 261212-090912-4c2c4c, -122626-dd8b57, -181007-eab572)."""
    import code_entry
    R, B = "a" * 40, "b" * 40
    home = tmp_path / "prep-base"
    snap = tmp_path / "snapshots" / SPLIT
    snap.mkdir(parents=True)
    monkeypatch.setenv("MML_CODEPREP_DIR", str(home))
    monkeypatch.setattr(runner, "git", lambda *a, **kw: a[-1].split("^")[0] if a[0] == "rev-parse" else "")
    monkeypatch.setattr(runner.codesnap, "resolve", lambda sha, root: (snap, "d" * 64, "split"))
    body = (ROOT / "tools/mjs/portable_code.py").read_bytes()
    for option in drop:
        line = f'    p.add_argument("{option}")\n'.encode()
        assert line in body
        body = body.replace(line, b"")
    # an older main() never read the options it lacks: the copy's call reads them by getattr (the parser is the point)
    call = b"base=a.base, base_from=a.base_from)"
    assert call in body
    body = body.replace(call, b'base=getattr(a, "base", None), base_from=getattr(a, "base_from", None))')

    def show(args, **kw):
        return body if args[-1].endswith(":tools/mjs/portable_code.py") else (ROOT / "requirements.txt").read_bytes()
    monkeypatch.setattr(runner.subprocess, "check_output", show)
    monkeypatch.setattr(runner, "publish_all", lambda items, ref, audit=True: 0)
    monkeypatch.setattr(runner, "submodules", lambda *a: iter(()))
    monkeypatch.setattr(portable_code, "base_commit", lambda sha, root: B)
    canon = fake_base(home / ("mml-codeprep-" + "1" * 12 + "-" + "1" * 20), B)
    calls = []

    def run(args, **kw):
        calls.append(list(args))
        return subprocess.CompletedProcess(args, 0, stdout="261212-000000-abcdef\n")
    monkeypatch.setattr(runner.subprocess, "run", run)
    runner.code_portable_prepare(R, OPTS, ["bash", "-c", "ninja"], ["c" * 40])
    submit, = calls
    entry = submit[submit.index("--") + 1:]
    assert entry[:2] == ["python3", "-c"] and entry == code_entry.bootstrap(*entry[3:6], entry[6:])
    rev, folder, digest, *command = entry[3:]                   # code_entry.main's split; it runs COMMAND in REV's checkout
    assert (rev, folder, digest) == (R, str(snap), "d" * 64)
    assert command[:3] == [".venv/bin/python", "tools/mjs/portable_code.py", "prepare"]
    module, seen = _rev_prepare(tmp_path, body, "rev_portable_code_" + "_".join(o.strip("-").replace("-", "_") for o in drop))
    assert module.main(command[2:]) == 0                       # from the `prepare` verb on, as REV's main() reads it
    (key, sha, refs, cmd, snapshot, snap_digest, snap_kind, out), kw = seen[0]
    assert (sha, refs, cmd, snapshot, snap_digest, snap_kind) == (R, ["c" * 40], NINJA_WORKER, str(snap), "d" * 64,
                                                                  "split")
    assert kw.get("base") == (None if "--base" in drop else B)
    assert kw.get("base_from") == (None if "--base-from" in drop else str(canon))


# --- m7-thinbundle1fix2: overlapping FIRST preparations of one base commit submit the same (winning) base ---

def _finish(monkeypatch, key, rev, snapshot, refs=()):
    """run.code_portable_finish for the preparation KEY with MJS, verdicts and the submission record stubbed only for the
    call (subprocess.run is the module's own: git and cp must run for real after it): (exit, the child's `mjs run` argv)."""
    submits = []
    real = subprocess.run

    def run(args, **kw):
        if args[:2] == ["mjs", "wait"]:
            return subprocess.CompletedProcess(args, 0)
        if args[:2] != ["mjs", "run"]:
            return real(args, **kw)
        submits.append(list(args))
        return subprocess.CompletedProcess(args, 0, stdout="261213-000000-abcdef\n", stderr="")
    pending = dict(sha=rev, opts=["-d", "-c", "4", "-m", "8G", "-t", "1h", "--key", "k-" + rev[:8]], command=["ninja"],
                   refs=list(refs), folder=snapshot, kind="split", key=key, job="261213-000000-" + key[-6:])
    with monkeypatch.context() as m:
        m.setattr(runner.subprocess, "run", run)
        m.setattr(runner.verdicts, "publish_rev", lambda sha, root, portable_dir=None: (None, []))
        m.setattr(runner, "record_submission", lambda *a: None)
        code = runner.code_portable_finish(pending)
    child, = submits
    return code, child


def _inputs(child):
    return [Path(child[i + 1]) for i, a in enumerate(child) if a == "--input"]


def test_overlapping_first_preparations_submit_the_same_winning_base(repo, tmp_path, closure, monkeypatch):
    """Fails at 6fa34f93b4 (m7-thinbundle1fix1 review finding 1): two preparations of different keys submitted while their
    base commit had no canonical base yet both ran without --base-from, each bundled the base itself (other bytes: another
    host's packs), and the later finisher pinned nothing new but still submitted its OWN base folder and manifest, so two
    content-named bases went to the farm for one commit. Now the later finisher submits a new content-named stage whose
    manifest names the winning (pinned) base; its own per-key outputs stay as they are."""
    r, c = repo
    home = tmp_path / "home"
    monkeypatch.setenv("MML_CODEPREP_DIR", str(home))
    assert portable_code.canonical_base(c["i2"]) is None              # both are submitted before any base exists
    r2 = other_clone(r, tmp_path)
    keys, recs = {}, {}
    for name, rev, root in (("a", c["l1"], r), ("b", c["l2"], r2)):
        key = portable_code.prep_key(rev, [], ["ninja"], SPLIT, "d" * 64, "img", c["i2"])
        isolated = tmp_path / ("job-" + name) / key                       # each job sees only its own --out folder
        isolated.mkdir(parents=True)
        portable_code.prepare(key, rev, [], ["ninja"], "/x/" + SPLIT, "d" * 64, "split", isolated, root=root, base=c["i2"])
        home.mkdir(exist_ok=True)
        subprocess.run(["cp", "-a", str(isolated), str(home / key)], check=True)    # MJS copies the job's folder back
        keys[name] = key
        recs[name] = json.loads((home / key / "record.json").read_text())
    assert recs["a"]["base"] != recs["b"]["base"]                     # two different bundles of one commit
    before = {p: p.read_bytes() for p in (home / keys["b"]).rglob("*") if p.is_file()}
    # A finishes first: it pins its base and submits exactly what it prepared (a single preparation is unchanged)
    code_a, child_a = _finish(monkeypatch, keys["a"], c["l1"], "/x/" + SPLIT)
    staged_a = home / keys["a"] / recs["a"]["staged"]
    won = home / keys["a"] / recs["a"]["base"]
    assert code_a == 0 and portable_code.canonical_base(c["i2"]) == won
    assert _inputs(child_a)[:2] == [staged_a, won]
    assert child_a[child_a.index("--") + 1:][1:4] == [f"{staged_a.name}/entry.sh", staged_a.name, recs["a"]["digest"]]
    # B finishes second: the same base folder as A, through a new stage whose manifest names it
    code_b, child_b = _finish(monkeypatch, keys["b"], c["l2"], "/x/" + SPLIT)
    assert code_b == 0
    inputs_b = _inputs(child_b)
    bases_b = [p for p in inputs_b if portable_code.BASE.fullmatch(p.name)]
    assert bases_b == [won]
    staged_b = inputs_b[0]
    assert staged_b.parent == home / keys["b"] and staged_b.name != recs["b"]["staged"]
    manifest_b = json.loads((staged_b / "manifest.json").read_text())
    manifest_a = json.loads((staged_a / "manifest.json").read_text())
    assert manifest_b["base"] == manifest_a["base"] == {"folder": won.name, "commit": c["i2"],
                                                        "bundle_sha256": won.name[len("code-base-"):]}
    digest_b = child_b[child_b.index("--") + 1:][3]
    assert staged_b.name == "code-" + digest_b and portable_code.complete_stage(staged_b)
    assert portable_code.sha256((staged_b / "SHA256SUMS").read_bytes()) == digest_b
    # B's own outputs are untouched (content-named folders never change)
    assert {p: p.read_bytes() for p in before} == before
    # the job B submits clones REV over the winning base, from only what MJS copies
    job = tmp_path / "job-b-child"
    job.mkdir()
    for folder in (staged_b, won):
        subprocess.run(["cp", "-a", str(folder), str(job)], check=True)
    root, _ = job_clone(tmp_path, job / staged_b.name, "clone-b")
    assert git(root, "rev-parse", "HEAD") == c["l2"]
    # a second finish of B (the gate rerun) reuses that stage: same name, same bytes
    code_b2, child_b2 = _finish(monkeypatch, keys["b"], c["l2"], "/x/" + SPLIT)
    assert code_b2 == 0 and _inputs(child_b2) == inputs_b
    # a later preparation named the pinned folder (--base-from) holds a copy of the same content: its own stage and folder go
    key_c = portable_code.prep_key(c["l2"], [c["o1"]], ["ninja"], SPLIT, "d" * 64, "img", c["i2"], won)
    out_c = portable_code.out_dir(key_c)
    out_c.mkdir(parents=True)
    rec_c = portable_code.prepare(key_c, c["l2"], [c["o1"]], ["ninja"], "/x/" + SPLIT, "d" * 64, "split", out_c, root=r,
                                  base=c["i2"], base_from=won)
    assert rec_c["base"] == won.name
    code_c, child_c = _finish(monkeypatch, key_c, c["l2"], "/x/" + SPLIT, refs=[c["o1"]])
    assert code_c == 0
    assert _inputs(child_c)[:2] == [out_c / rec_c["staged"], out_c / won.name]
