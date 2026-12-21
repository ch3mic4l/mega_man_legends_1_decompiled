"""m7-toollayers1: stable content-addressed tool layers and submodule layers for portable MJS jobs.

Every layer is a plain folder `<prefix>-<sha256>` holding only layer.tar (sha256 = the name's hash); building twice from the
same sources gives the same names, changing one input changes only that layer's name, a cached layer is reused without
re-reading it, the per-submission code-<DIGEST>/ holds no tools or submodules, and the job entry refuses a missing or
mismatched layer. Invented files only; no MJS job."""
import hashlib
import io
import json
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tarfile

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path[:0] = [str(ROOT / "tools" / "mjs")]
import layers  # noqa: E402
import portable_code  # noqa: E402
import portable_code_entry  # noqa: E402

SPLIT = "split-" + "c" * 64
GIT_ENV = {**os.environ, "GIT_AUTHOR_NAME": "t", "GIT_AUTHOR_EMAIL": "t@t", "GIT_COMMITTER_NAME": "t",
           "GIT_COMMITTER_EMAIL": "t@t", "GIT_AUTHOR_DATE": "@0 +0000", "GIT_COMMITTER_DATE": "@0 +0000"}


def fake_sources(src):
    """{layer: {archive name: path}} of invented files, one small set per code layer."""
    out = {}
    for layer in layers.CODE_LAYERS:
        d = src / layer
        d.mkdir(parents=True, exist_ok=True)
        files = {}
        for i in range(2):
            p = d / f"f{i}"
            if not p.exists():
                p.write_bytes(f"{layer} {i}\n".encode() * 10)
            files[f"{layer}/f{i}"] = p
        out[layer] = files
    return out


@pytest.fixture
def fake(tmp_path, monkeypatch):
    src = tmp_path / "src"
    table = fake_sources(src)
    monkeypatch.setattr(layers, "sources", lambda layer, root: dict(table[layer]))
    monkeypatch.setattr(layers, "close_libraries", lambda files, provided=(): (2, 17))
    return src, table


def names(built):
    return [f.name for f, _rec in built]


def test_layers_are_plain_content_named_and_deterministic(tmp_path, fake):
    """Fails at BASE (no tools/mjs/layers.py: one code-tools-<sha>/tools.tar of everything)."""
    a = layers.code_layers(ROOT, tmp_path / "c1")
    b = layers.code_layers(ROOT, tmp_path / "c2")           # a second, cold cache: the same bytes, the same names
    assert names(a) == names(b)
    assert [n.split("-")[1] for n in names(a)] == list(layers.CODE_LAYERS)
    for folder, rec in a:
        assert layers.TOOLS_NAME.fullmatch(folder.name)
        assert sorted(p.name for p in folder.iterdir()) == ["layer.tar"]
        assert not any(p.is_symlink() for p in folder.rglob("*"))
        assert hashlib.sha256((folder / "layer.tar").read_bytes()).hexdigest() == folder.name[-64:]
        assert layers.verify(folder) == folder / "layer.tar"
        with tarfile.open(folder / "layer.tar") as t:
            for m in t.getmembers():
                assert (m.mtime, m.uid, m.gid, m.uname, m.gname) == (0, 0, 0, "", "") and m.isfile()


def test_changing_one_input_renames_only_that_layer(tmp_path, fake):
    src, _table = fake
    before = names(layers.code_layers(ROOT, tmp_path / "c"))
    (src / "venv" / "f1").write_bytes(b"a bumped package\n")          # a venv-only change
    after = names(layers.code_layers(ROOT, tmp_path / "c"))
    changed = [i for i, (x, y) in enumerate(zip(before, after)) if x != y]
    assert changed == [layers.CODE_LAYERS.index("venv")]


def test_unchanged_inputs_reuse_the_cache_without_reading_or_hashing(tmp_path, fake, monkeypatch):
    first = names(layers.code_layers(ROOT, tmp_path / "c"))
    for name in ("write_tar", "sha256_file", "close_libraries"):
        monkeypatch.setattr(layers, name, lambda *a, _n=name, **k: pytest.fail(f"rebuilt: layers.{_n}"))
    assert names(layers.code_layers(ROOT, tmp_path / "c")) == first


def test_a_sibling_cache_is_linked_not_rebuilt(tmp_path, fake, monkeypatch):
    """The preparation job of another key built the layers at home: this one hard-links them into its own folder."""
    base = tmp_path / "prep"
    first = layers.code_layers(ROOT, base / "key1")
    monkeypatch.setattr(layers, "write_tar", lambda *a, **k: pytest.fail("rebuilt a layer a sibling holds"))
    again = layers.code_layers(ROOT, base / "key2", search=[base])
    assert names(again) == names(first)
    for (mine, _r), (theirs, _s) in zip(again, first):
        assert mine.parent == base / "key2"
        assert (mine / "layer.tar").stat().st_ino == (theirs / "layer.tar").stat().st_ino


def test_a_changed_recorded_source_is_a_cache_miss(tmp_path, fake):
    src, _table = fake
    first = names(layers.code_layers(ROOT, tmp_path / "c"))
    p = src / "psxcc" / "f0"
    st = p.stat()
    p.write_bytes(b"x" * st.st_size)                   # same size, new bytes and mtime: the fingerprint changes
    os.utime(p, ns=(st.st_atime_ns, st.st_mtime_ns + 10**9))
    again = names(layers.code_layers(ROOT, tmp_path / "c"))
    assert again[3] != first[3] and again[:3] == first[:3]


def member_mode(folder, name):
    with tarfile.open(folder / "layer.tar") as t:
        return t.getmember(name).mode


@pytest.mark.parametrize("before,after", [(0o644, 0o755), (0o755, 0o644)], ids=["gains-x", "loses-x"])
def test_a_permission_only_change_gives_the_cold_build(tmp_path, fake, before, after):
    """m7-toollayers1fix1 (review P2): write_tar archives 0755/0644 from the executable bit, so a chmod that keeps size and
    mtime must miss the warm cache: the warm rebuild equals a cold build (name = content hash, member mode), both directions.
    Fails at BASE (the fingerprint and recorded sources held path, size and mtime only: the warm build kept the old mode)."""
    src, _table = fake
    p = src / "psxcc" / "f0"
    p.chmod(before)
    warm0 = layers.code_layers(ROOT, tmp_path / "warm")
    assert member_mode(warm0[3][0], "psxcc/f0") == before
    st = p.stat()
    p.chmod(after)
    os.utime(p, ns=(st.st_atime_ns, st.st_mtime_ns))
    assert (p.stat().st_size, p.stat().st_mtime_ns) == (st.st_size, st.st_mtime_ns)    # permission-only
    warm = layers.code_layers(ROOT, tmp_path / "warm")
    cold = layers.code_layers(ROOT, tmp_path / "cold")
    assert names(warm) == names(cold)
    assert names(warm)[3] != names(warm0)[3] and names(warm)[:3] == names(warm0)[:3]
    assert member_mode(warm[3][0], "psxcc/f0") == member_mode(cold[3][0], "psxcc/f0") == after
    assert hashlib.sha256((warm[3][0] / "layer.tar").read_bytes()).hexdigest() == names(cold)[3][-64:]


def test_a_format_1_index_record_is_rebuilt(tmp_path, fake, monkeypatch):
    """An index record from before the executable bit (four-field sources, no index_format) is never reused, even when a
    record of that shape sits at the current fingerprint's file name: the layer is rebuilt once and the record rewritten."""
    cache = tmp_path / "c"
    first = layers.code_layers(ROOT, cache)
    for index in sorted((cache / "index").glob("*.json")):
        rec = json.loads(index.read_text())
        rec.pop("index_format")
        rec["sources"] = [row[:4] for row in rec["sources"]]
        index.write_text(json.dumps(rec))
    built = []
    real = layers.write_tar
    monkeypatch.setattr(layers, "write_tar", lambda *a, **k: (built.append(a[0]), real(*a, **k))[1])
    again = layers.code_layers(ROOT, cache)
    assert names(again) == names(first) and len(built) == len(layers.CODE_LAYERS)
    for index in (cache / "index").glob("*.json"):
        rec = json.loads(index.read_text())
        assert rec["index_format"] == layers.INDEX_FORMAT and all(len(row) == 5 for row in rec["sources"])


def test_a_layer_folder_with_a_link_or_another_file_is_refused(tmp_path):
    folder = tmp_path / ("tools-venv-" + "0" * 64)
    folder.mkdir()
    (folder / "layer.tar").write_bytes(b"")
    (folder / "extra").symlink_to(folder / "layer.tar")
    with pytest.raises(ValueError, match="no link or special file"):
        layers.check_plain(folder)
    (folder / "extra").unlink()
    (folder / "x").write_bytes(b"")
    with pytest.raises(ValueError, match="exactly one regular file"):
        layers.check_plain(folder)
    (folder / "x").unlink()
    with pytest.raises(ValueError, match="does not match its name"):
        layers.verify(folder)


def git(cwd, *args):
    subprocess.run(["git", "-c", "core.hooksPath=/dev/null", "-c", "protocol.file.allow=always", *args], cwd=cwd,
                   env=GIT_ENV, check=True, capture_output=True)


def repo_with_submodule(tmp_path):
    sub = tmp_path / "subsrc"
    sub.mkdir()
    (sub / "s.txt").write_text("sub\n")
    git(sub, "init", "-q")
    git(sub, "add", "-A")
    git(sub, "commit", "-qm", "s")
    repo = tmp_path / "repo"
    repo.mkdir()
    for name in portable_code.ENTRY_FILES:
        (repo / name).parent.mkdir(parents=True, exist_ok=True)
        (repo / name).write_text("# " + name + "\n")
    git(repo, "init", "-q")
    git(repo, "submodule", "add", "-q", str(sub), "tools/thing")
    git(repo, "add", "-A")
    git(repo, "commit", "-qm", "x")
    sha = subprocess.check_output(["git", "rev-parse", "HEAD"], cwd=repo, text=True).strip()
    return repo, sha


def test_staged_folder_holds_no_tools_or_submodules(tmp_path, fake, monkeypatch):
    """Fails at BASE: code-<DIGEST>/ held one `sub-<path>.tar` per submodule, the closure was one code-tools-<sha>. Since the
    lane3 landing (m7-lane3land1) the submodules are m7-thinbundle1's one `code-subs-<sha>` folder, not `sub-` layers."""
    repo, sha = repo_with_submodule(tmp_path)
    monkeypatch.setattr(portable_code, "check_layout", lambda shas, root: None)
    cache = tmp_path / "cache"
    staged, digest, folders = portable_code.stage(sha, ["ninja"], "/x/" + SPLIT, "d" * 64, "split", root=repo, cache=cache)
    assert sorted(p.name for p in staged.iterdir()) == ["SHA256SUMS", "entry.py", "entry.sh", "layers.txt", "manifest.json",
                                                       "repo.bundle", "workbase.sh"]  # workbase.sh: m7-farmtail1fix1
    assert not any(p.suffix == ".tar" for p in staged.rglob("*"))
    listed = (staged / "layers.txt").read_text().split()
    assert listed == [f.name for f in folders]
    assert [n.split("-")[1] for n in listed] == list(layers.CODE_LAYERS) and len(listed) == 4
    for f in folders:
        layers.verify(f)
    manifest = json.loads((staged / "manifest.json").read_text())
    assert manifest["layers"] == listed and "layer" not in manifest["submodules"][0]
    assert manifest["layerset"] == layers.layer_set(listed)[1]
    # the submodule archive is the pinned commit's, in the content-named code-subs folder (the job re-creates the tree)
    subbed = cache / manifest["subs"]["folder"]
    assert portable_code.SUBS.fullmatch(subbed.name)
    with tarfile.open(subbed / "sub-tools--thing.tar") as t:
        assert "s.txt" in t.getnames()
    # a second staging at the same revision: the same layer names and DIGEST (MJS sends nothing it holds)
    again = portable_code.stage(sha, ["ninja"], "/x/" + SPLIT, "d" * 64, "split", root=repo, cache=tmp_path / "cache2")
    assert again[1] == digest and [f.name for f in again[2]] == listed


def test_job_argv_names_the_layer_set_and_parses_both_forms():
    staged, digest = "code-" + "e" * 64, "e" * 64
    set_id = layers.layer_set(["tools-python-" + "1" * 64])[1]
    argv = portable_code.job_argv(staged, digest, set_id, SPLIT, ["bash", "-c", "x"])
    assert argv == ["sh", staged + "/entry.sh", staged, digest, set_id, SPLIT, "bash", "-c", "x"]
    assert portable_code.parse_argv(argv)[2] == set_id
    old = argv[:4] + ["code-tools-" + "f" * 64] + argv[5:]          # a format-2 job (before m7-toollayers1) still parses
    assert portable_code.parse_argv(old)[2] == "code-tools-" + "f" * 64
    assert portable_code.parse_argv(argv[:4] + ["layers-xyz"] + argv[5:]) is None


# --- the job side --------------------------------------------------------------------------------------------------------------
ENTRY_SH = ROOT / "tools/mjs/portable_code_entry.sh"


def tar_of(files):
    buf = io.BytesIO()
    with tarfile.open(fileobj=buf, mode="w") as t:
        for name, (body, mode) in sorted(files.items()):
            info = tarfile.TarInfo(name)
            info.size, info.mode = len(body), mode
            t.addfile(info, io.BytesIO(body))
    return buf.getvalue()


def layer_dir(job, prefix, files):
    data = tar_of(files)
    folder = job / f"{prefix}-{hashlib.sha256(data).hexdigest()}"
    folder.mkdir()
    (folder / "layer.tar").write_bytes(data)
    return folder.name


def job_folder(tmp_path):
    """A job folder: the staged folder and the four tool layers (the python one with a fake interpreter)."""
    job = tmp_path / "job"
    job.mkdir()
    # the entry removes code-work when it exits (mml1-1.0's cleanup trap), so the fake interpreter lists the tool tree first;
    # the entry's version probe (`python3 -c ...`) is answered quietly, as a real Python >= 3.10 would
    fake_python = (b'#!/bin/sh\n[ "$1" = -c ] && exit 0\n'
                   b'(cd "$4/tools" && find . -type f | sort | sed "s|^./|tool |")\necho "handover $*"\n')
    listed = [layer_dir(job, "tools-python", {"py/bin/python3": (fake_python, 0o755)}),
              layer_dir(job, "tools-venv", {"py/lib/v.txt": (b"v", 0o644)}),
              layer_dir(job, "tools-binutils", {"bin/b.txt": (b"b", 0o644)}),
              layer_dir(job, "tools-psxcc", {"psx/p.txt": (b"p", 0o644)})]
    listing, set_id = layers.layer_set(listed)
    small = {"manifest.json": b"{}\n", "entry.py": b"# fake\n", "layers.txt": listing}
    sums = "".join(f"{hashlib.sha256(b).hexdigest()}  {n}\n" for n, b in sorted(small.items())).encode()
    digest = hashlib.sha256(sums).hexdigest()
    staged = job / ("code-" + digest)
    staged.mkdir()
    for name, body in small.items():
        (staged / name).write_bytes(body)
    (staged / "SHA256SUMS").write_bytes(sums)
    (job / SPLIT).mkdir()
    shutil.copyfile(ENTRY_SH, staged / "entry.sh")
    argv = ["/bin/sh", f"{staged.name}/entry.sh", staged.name, digest, set_id, SPLIT, "make", "pc-check"]
    return argv, job, staged.name, listed


def run_entry(argv, job, tmp_path):
    """The entry in JOB with an MJS scratch folder beside it (m7-scratchwork1: the work tree goes there, no stderr note)."""
    (tmp_path / "scratch").mkdir(exist_ok=True)
    return subprocess.run(argv, cwd=job, capture_output=True, text=True,
                          env={"HOME": str(tmp_path), "PATH": "/usr/bin:/bin", "MJS_SCRATCH": str(tmp_path / "scratch")})


def test_entry_assembles_the_tool_tree_from_the_layers(tmp_path):
    argv, job, staged, _listed = job_folder(tmp_path)
    r = run_entry(argv, job, tmp_path)
    assert (r.returncode, r.stderr) == (0, "")
    work = (tmp_path / "scratch").resolve() / "code-work"
    assert r.stdout.splitlines()[-1] == f"handover {staged}/entry.py {staged} {SPLIT} {work} make pc-check"
    assert [l[5:] for l in r.stdout.splitlines() if l.startswith("tool ")] == \
        ["bin/b.txt", "psx/p.txt", "py/bin/python3", "py/lib/v.txt"]
    assert not work.exists() and not (job / "code-work").exists()             # removed on exit


@pytest.mark.parametrize("how", ["missing", "mismatched", "linked", "extra file", "other set"])
def test_entry_refuses_a_missing_or_mismatched_layer(tmp_path, how):
    """Fails at BASE (the entry took one code-tools-<sha> and knew no layer)."""
    argv, job, _staged, listed = job_folder(tmp_path)
    venv = job / listed[1]
    want = {"missing": f"portable-code: layer {listed[1]} missing (not copied into the job folder)",
            "mismatched": f"portable-code: layer {listed[1]} does not match its name",
            "linked": f"portable-code: layer {listed[1]} must hold only layer.tar (no link or other file)",
            "extra file": f"portable-code: layer {listed[1]} must hold only layer.tar (no link or other file)",
            "other set": "portable-code: layers.txt differs from the job's layer set"}[how]
    if how == "missing":
        shutil.rmtree(venv)
    elif how == "mismatched":
        (venv / "layer.tar").write_bytes(tar_of({"py/lib/v.txt": (b"changed", 0o644)}))
    elif how == "linked":
        (venv / "x").symlink_to(venv / "layer.tar")
    elif how == "extra file":
        (venv / "x").write_bytes(b"")
    else:
        argv[4] = "layers-" + "0" * 64
    r = run_entry(argv, job, tmp_path)
    assert (r.returncode, r.stdout, r.stderr) == (2, "", want + "\n")


def test_entry_py_refuses_a_manifest_mismatch(tmp_path):
    _argv, job, staged, listed = job_folder(tmp_path)
    staged = job / staged
    manifest = {"layers": listed, "submodules": [{"path": "tools/thing"}]}
    portable_code_entry.check_layers(staged, manifest)                      # the matching manifest passes
    # the merged layout has the four tool layers only (the submodules ride in code-subs-<sha>): drop one to mismatch
    for bad, msg in [({**manifest, "layers": listed[:3]}, "differ from layers.txt"),
                     ({**manifest, "layers": listed[:3] + ["sub-tools--thing-" + "5" * 64]}, "differ from layers.txt"),
                     ({**manifest, "layers": listed[:1] * 2 + listed[2:]}, "differ from layers.txt")]:
        with pytest.raises(ValueError, match=msg):
            portable_code_entry.check_layers(staged, bad)
    shutil.rmtree(job / listed[2])
    with pytest.raises(ValueError, match="missing in the job folder"):
        portable_code_entry.check_layers(staged, manifest)


def test_binutils_layer_carries_the_sanitizer_runtimes(monkeypatch):
    """m7-sanbuildfarm1fix1's runtimes (lib/<SONAME>) ride in the binutils layer since the layers replaced the single closure
    (m7-trynow3fix1, merge of mml1-1.0): the portable functest build's -fsanitize binary loads them via LD_LIBRARY_PATH."""
    monkeypatch.setattr(layers, "_which", lambda name, what="portable code": Path("/invented/" + name))
    monkeypatch.setattr(layers.shutil, "which", lambda name: "/invented/" + name if name in ("cpp-12", "gcc") else None)
    monkeypatch.setattr(layers.subprocess, "check_output", lambda *a, **k: "/usr/lib/gcc/x86_64-linux-gnu/12/cc1\n")
    monkeypatch.setattr(Path, "is_file", lambda self: True)
    monkeypatch.setattr(layers, "sanitizer_runtimes", lambda: {"lib/libasan.so.8": Path("/invented/libasan.so.8.0.0")})
    got = layers.sources("binutils", Path("/invented-root"))
    assert got["lib/libasan.so.8"] == Path("/invented/libasan.so.8.0.0")
    assert "bin/mipsel-linux-gnu-as" in got
