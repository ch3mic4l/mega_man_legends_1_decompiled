"""tools/fakematch.py's per-process source-tree cache (m7-fmspeed1): cpp_tree extracts a (commit, source directory) tree once and
hands the same tree to later read-only callers; a writer gets a private copy; a revision that is not a full commit id is never
reused; a failed extraction caches nothing."""
import os
import subprocess
import sys
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
import fakematch  # noqa: E402

SRC = "src/ovl/st05/title_intro_raid_scenes.c"
OTHER = "src/ovl/st06/area_spawns_and_city_hall_scenes.c"


def git(repo, *args):
    return subprocess.run(["git", "-C", str(repo), *args], check=True, capture_output=True, text=True).stdout.strip()


def _commit(repo, msg):
    git(repo, "add", ".")
    git(repo, "-c", "user.name=t", "-c", "user.email=t@t", "commit", "-qm", msg)
    return git(repo, "rev-parse", "HEAD")


@pytest.fixture
def repo(tmp_path, monkeypatch):
    """A repository with two commits that differ in one header; the cwd is the repository (cpp_tree reads the cwd's git)."""
    r = tmp_path / "repo"
    (r / "config").mkdir(parents=True)
    (r / "config/units.us.yaml").write_text("overlays: {compiler: overlays}\n")
    (r / "config/compilers.yaml").write_text(
        "default: {g: 0, cpp: {flags: [-undef, -nostdinc, -Iinclude]}}\n"
        "units: {overlays: {cpp: {flags: [-undef, -nostdinc, -Iinclude, -DVERSION_US]}}}\n")
    (r / "include").mkdir()
    (r / "include/a.h").write_text("#define A 1\n")
    for path in (SRC, OTHER):
        (r / path).parent.mkdir(parents=True, exist_ok=True)
        (r / path).write_text('#include "a.h"\nint x = A;\n')
    git(r.parent, "init", "-q", str(r))
    first = _commit(r, "one")
    (r / "include/a.h").write_text("#define A 2\n")
    second = _commit(r, "two")
    monkeypatch.chdir(r)
    monkeypatch.setattr(fakematch, "_tree_cache", fakematch.collections.OrderedDict())
    monkeypatch.setattr(fakematch, "_tree_pins", fakematch.collections.Counter())
    monkeypatch.setattr(fakematch, "_tree_home", [])
    calls = []
    real = fakematch._extract_tree
    monkeypatch.setattr(fakematch, "_extract_tree", lambda rev, path, dest: (calls.append((rev, path)), real(rev, path, dest))[1])
    return r, first, second, calls


def _header(rev, path=SRC, writable=False):
    with fakematch.cpp_tree(rev, path, writable=writable) as (root, _):
        return root, (root / "include/a.h").read_text()


# (a) Identity: the key is the full commit id and the source directory; each input changed alone gives a new extraction.
def test_same_commit_and_directory_reuses_one_tree(repo):
    _, first, _, calls = repo
    a, text_a = _header(first)
    b, text_b = _header(first)
    assert a == b and text_a == text_b == "#define A 1\n" and len(calls) == 1


def test_another_commit_is_not_reused(repo):
    _, first, second, calls = repo
    a, text_a = _header(first)
    b, text_b = _header(second)
    assert a != b and (text_a, text_b) == ("#define A 1\n", "#define A 2\n") and len(calls) == 2


def test_another_source_directory_is_not_reused(repo):
    _, first, _, calls = repo
    a, _ = _header(first, SRC)
    b, _ = _header(first, OTHER)
    assert a != b and len(calls) == 2 and (b / OTHER).exists()


@pytest.mark.parametrize("name", ["HEAD", "HEAD~0", "master~0"])
def test_a_revision_name_is_never_reused(repo, name):
    r, first, second, calls = repo
    if name.startswith("master"):
        name = git(r, "rev-parse", "--abbrev-ref", "HEAD") + "~0"
    assert fakematch.tree_key(name, SRC) is None
    _header(name)
    _header(name)
    assert len(calls) == 2 and not fakematch._tree_cache


@pytest.mark.parametrize("rev", ["abc1234", "A" * 40, "0" * 39, "0" * 41])
def test_only_a_full_lowercase_commit_id_is_a_key(rev):
    assert fakematch.tree_key(rev, SRC) is None
    assert fakematch.tree_key("0" * 40, SRC) == ("0" * 40, "src/ovl/st05")


def test_a_writer_gets_a_private_copy_and_the_cached_tree_is_unchanged(repo):
    _, first, _, calls = repo
    shared, _ = _header(first)
    with fakematch.cpp_tree(first, SRC, writable=True) as (root, _):
        assert root != shared
        (root / "include/a.h").write_text("#define A 99\n")
        (root / SRC).write_text("changed\n")
    assert (shared / "include/a.h").read_text() == "#define A 1\n"
    assert (shared / SRC).read_text() == '#include "a.h"\nint x = A;\n'
    assert _header(first)[1] == "#define A 1\n" and len(calls) == 1


def test_preprocessed_unit_with_edits_does_not_leak_into_the_cache(repo):
    _, first, _, _ = repo
    pytest.importorskip("yaml")
    edited = fakematch.preprocessed_unit(first, SRC, "ps1", (("include/a.h", ((10, 11, "7"),)),))
    plain = fakematch.preprocessed_unit(first, SRC, "ps1")
    assert any(t[1] == "7" for t in edited[1]) and not any(t[1] == "7" for t in plain[1])


def test_eviction_keeps_the_newest_and_never_an_in_use_tree(repo, monkeypatch):
    _, first, second, _ = repo
    monkeypatch.setattr(fakematch, "TREE_CACHE_MAX", 1)
    with fakematch.cpp_tree(first, SRC) as (held, _):
        b, _ = _header(second)                  # over the limit while `held` is in use: `held` stays
        assert held.exists() and (held / "include/a.h").read_text() == "#define A 1\n"
    c, _ = _header(first, OTHER)               # nothing in use: only the newest stays
    assert not held.exists() and not b.exists() and c.exists()
    assert list(fakematch._tree_cache) == [(first, "src/ovl/st06")]


# (b)/(c) Fail closed and exit status: git archive or tar exiting non-zero raises, and nothing is cached.
def test_a_failed_git_archive_raises_and_caches_nothing(repo):
    with pytest.raises(subprocess.CalledProcessError):
        _header("f" * 40)
    assert not fakematch._tree_cache


def test_a_failed_tar_raises_and_caches_nothing(repo, tmp_path, monkeypatch):
    _, first, _, _ = repo
    bin_dir = tmp_path / "bin"
    bin_dir.mkdir()
    (bin_dir / "tar").write_text("#!/bin/sh\nexit 2\n")
    (bin_dir / "tar").chmod(0o755)
    monkeypatch.setenv("PATH", f"{bin_dir}{os.pathsep}{os.environ['PATH']}")
    with pytest.raises(subprocess.CalledProcessError):
        _header(first)
    assert not fakematch._tree_cache
    assert not any(Path(fakematch._tree_dir()).iterdir())


def test_a_failed_extraction_for_a_writer_raises(repo):
    with pytest.raises(subprocess.CalledProcessError):
        _header("e" * 40, writable=True)
    assert not fakematch._tree_cache


# The cache lives only as long as the process: its directory is removed at exit (so the tool version is fixed for its life).
def test_the_cache_directory_is_removed_at_exit(tmp_path):
    code = ("import sys; sys.path.insert(0, %r); import fakematch; print(fakematch._tree_dir())" % str(ROOT / "tools"))
    out = subprocess.run([sys.executable, "-c", code], check=True, capture_output=True, text=True).stdout.strip()
    assert out and not Path(out).exists()
