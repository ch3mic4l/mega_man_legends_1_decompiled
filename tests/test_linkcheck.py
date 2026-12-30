"""Tests for tools/linkcheck.py (planted dead links, GitHub slug rules, and contract matrix rows a-f)."""
from __future__ import annotations

import os
import shutil
import stat
import subprocess
import sys
from pathlib import Path
from types import SimpleNamespace

import pytest

ROOT = Path(__file__).resolve().parents[1]
TOOL = ROOT / "tools" / "linkcheck.py"
sys.path.insert(0, str(ROOT / "tools"))

import linkcheck as lc  # noqa: E402


def _git(repo: Path, *args: str) -> str:
    proc = subprocess.run(
        ["git", *args],
        cwd=str(repo),
        capture_output=True,
        text=True,
        check=True,
    )
    return proc.stdout.strip()


def _init_repo(tmp_path: Path, files: dict[str, str | bytes]) -> Path:
    repo = tmp_path / "repo"
    repo.mkdir(parents=True)
    _git(repo, "init", "-q")
    _git(repo, "config", "user.email", "test@example.com")
    _git(repo, "config", "user.name", "Test")
    for rel, content in files.items():
        p = repo / rel
        p.parent.mkdir(parents=True, exist_ok=True)
        if isinstance(content, bytes):
            p.write_bytes(content)
        else:
            p.write_text(content, encoding="utf-8")
    _git(repo, "add", "-A")
    _git(repo, "commit", "-q", "-m", "init")
    return repo


def _run_cli(*args: str, cwd: Path | None = None) -> subprocess.CompletedProcess[str]:
    return subprocess.run(
        [sys.executable, str(TOOL), *args],
        cwd=str(cwd or ROOT),
        capture_output=True,
        text=True,
        check=False,
    )


# --- GitHub heading slug rules & code exclusion ------------------------------------------------------------

def test_github_slug_rules():
    assert lc.github_slug("Plain Heading") == "plain-heading"
    assert lc.github_slug("A & B") == "a--b"
    assert lc.github_slug("1.0 — Linux") == "10--linux"
    assert lc.github_slug("`Sce_flag_test` and `a + b`") == "sce_flag_test-and-a--b"
    assert lc.github_slug("See [the guide](a.md) (2.0)") == "see-the-guide-20"
    assert lc.github_slug("**Bold** *italic* _word_ `foo_bar` ~~old~~") == "bold-italic-word-foo_bar-old"
    assert lc.github_slug("Trailing ###") == "trailing-"
    assert lc.github_slug("Foo: bar/baz (qux)") == "foo-barbaz-qux"


def test_extract_anchors_repeated_html_setext_and_code_excluded():
    md = "\n".join([
        "# Repeat",
        "## Repeat",
        "### Repeat",
        "## Repeat-3",
        "## Repeat",
        '<a id="explicit-id"></a>',
        '<a name="legacy-name"></a>',
        "Inline `<a id=\"in-code\">` ignored",
        "Setext Title",
        "============",
        "",
        "---",
        "```md",
        "# Inside Fence",
        '<a id="fenced-id"></a>',
        "```",
        "~~~",
        "## Inside Tilde Fence",
        "~~~",
    ])
    anchors = lc.extract_anchors(md)
    assert {"repeat", "repeat-1", "repeat-2", "repeat-3", "repeat-4"} <= anchors
    assert {"explicit-id", "legacy-name", "setext-title"} <= anchors
    assert "in-code" not in anchors
    assert "inside-fence" not in anchors
    assert "fenced-id" not in anchors
    assert "inside-tilde-fence" not in anchors


def test_extract_links_skips_code_and_handles_forms():
    md = "\n".join([
        "Valid [one](a.md), [paren](dir/foo_(bar).md#sec), [titled](b.md \"Title\"), [angle](<c.md#x>).",
        "Inline `[dead](nope.md)` and ``[dead2](nope2.md)`` ignored.",
        "```",
        "[fenced](nope3.md)",
        "```",
        "[ref]: d.md#h1",
    ])
    links = lc.extract_links(md)
    assert links == [
        (1, "a.md"),
        (1, "dir/foo_(bar).md#sec"),
        (1, "b.md"),
        (1, "c.md#x"),
        (6, "d.md#h1"),
    ]


# --- Real-entry CLI & planted dead links (oracle: row d) ---------------------------------------------------

def test_clean_repo_passes_tree_and_rev(tmp_path):
    repo = _init_repo(tmp_path, {
        "README.md": (
            "# Home\n"
            "[guide](docs/guide.md#alpha--beta)\n"
            "[repeat](docs/guide.md#item-1)\n"
            "[html](docs/guide.md#custom-mark)\n"
            "[dir](docs/)\n"
            "[code](src/a.c#L10-L20)\n"
            "[ext](https://example.com/nope)\n"
            "Ignore `[dead](missing.md)` in code.\n"
        ),
        "docs/guide.md": (
            "# Alpha & Beta\n"
            "## Item\n"
            "## Item\n"
            '<a id="custom-mark"></a>\n'
            "[back](../README.md#home)\n"
        ),
        "src/a.c": "int main(void) { return 0; }\n",
    })
    for args in (["--root", str(repo)], ["HEAD", "--root", str(repo)]):
        res = _run_cli(*args)
        assert res.returncode == 0, res.stdout + res.stderr
        assert "0 dead link(s)" in res.stdout


def test_planted_dead_links_refused_independently(tmp_path):
    repo = _init_repo(tmp_path, {
        "README.md": (
            "# Home\n"
            "[missing file](docs/gone.md)\n"
            "[bad anchor](docs/guide.md#no-such-heading)\n"
            "[escape](../outside.md)\n"
            "[abs](/docs/guide.md)\n"
            "[dir anchor](docs/#sec)\n"
            "[bad code anchor](src/a.c#not-a-line)\n"
        ),
        "docs/guide.md": "# Real Heading\n",
        "src/a.c": "int x;\n",
    })
    expected = [
        "NOFILE README.md:2: docs/gone.md",
        "NOANCHOR README.md:3: docs/guide.md#no-such-heading",
        "NOFILE README.md:4: ../outside.md",
        "NOFILE README.md:5: /docs/guide.md",
        "NOANCHOR README.md:6: docs/#sec",
        "NOANCHOR README.md:7: src/a.c#not-a-line",
    ]
    for args in (["--root", str(repo)], ["HEAD", "--root", str(repo)]):
        res = _run_cli(*args)
        assert res.returncode == 1
        lines = res.stdout.strip().splitlines()
        assert lines[:-1] == expected
        assert "6 dead link(s)" in lines[-1]


# --- Contract matrix (a): Identity -------------------------------------------------------------------------

def test_identity_rev_sha_root_file_exclude(tmp_path):
    repo = _init_repo(tmp_path, {
        "a.md": "# A\n[b](b.md#sec)\n",
        "b.md": "# Sec\n",
    })
    sha1 = _git(repo, "rev-parse", "HEAD")
    # Second commit breaks b.md heading -> same ref "HEAD" now points to new SHA and must fail
    (repo / "b.md").write_text("# Renamed\n", encoding="utf-8")
    _git(repo, "commit", "-q", "-am", "rename heading")
    sha2 = _git(repo, "rev-parse", "HEAD")
    assert sha1 != sha2

    r1 = _run_cli(sha1, "--root", str(repo))
    r2 = _run_cli(sha2, "--root", str(repo))
    r_head = _run_cli("HEAD", "--root", str(repo))
    assert r1.returncode == 0 and f"rev:{sha1}" in r1.stdout
    assert r2.returncode == 1 and f"rev:{sha2}" in r2.stdout
    assert r_head.returncode == 1 and f"rev:{sha2}" in r_head.stdout

    # --exclude skips checking links in a.md -> clean
    r_exc = _run_cli(sha2, "--root", str(repo), "--exclude", "a.md")
    assert r_exc.returncode == 0
    # --file selects only b.md -> clean; --file a.md -> fails
    assert _run_cli(sha2, "--root", str(repo), "--file", "b.md").returncode == 0
    assert _run_cli(sha2, "--root", str(repo), "--file", "a.md").returncode == 1

    # Different --root repo gives its own result
    repo2 = _init_repo(tmp_path / "other", {"a.md": "# A\n[b](b.md#sec)\n", "b.md": "# Sec\n"})
    assert _run_cli("--root", str(repo2)).returncode == 0


# --- Contract matrix (b): Fail closed ----------------------------------------------------------------------

def test_fail_closed_bad_inputs_and_unreadable_files(tmp_path):
    # Missing root
    assert _run_cli("--root", str(tmp_path / "no-such-dir")).returncode == 2
    # Non-git directory
    nongit = tmp_path / "nongit"
    nongit.mkdir()
    assert _run_cli("--root", str(nongit)).returncode == 2

    repo = _init_repo(tmp_path, {"a.md": "# A\n"})
    # Unknown revision
    assert _run_cli("deadbeef" * 5, "--root", str(repo)).returncode == 2
    # --file untracked or non-.md
    assert _run_cli("--root", str(repo), "--file", "missing.md").returncode == 2
    (repo / "x.txt").write_text("hi\n", encoding="utf-8")
    _git(repo, "add", "x.txt")
    _git(repo, "commit", "-q", "-m", "txt")
    assert _run_cli("--root", str(repo), "--file", "x.txt").returncode == 2
    # All .md excluded -> nothing to check -> error, never vacuous pass
    assert _run_cli("--root", str(repo), "--exclude", "a.md").returncode == 2

    # Tracked .md deleted on disk (working tree mode)
    (repo / "a.md").unlink()
    res = _run_cli("--root", str(repo))
    assert res.returncode == 2 and "missing" in res.stderr

    # Invalid UTF-8 bytes in .md (working tree and rev mode)
    (repo / "a.md").write_bytes(b"# Bad \xff\xfe\n")
    assert _run_cli("--root", str(repo)).returncode == 2
    _git(repo, "commit", "-q", "-am", "bad utf8")
    assert _run_cli("HEAD", "--root", str(repo)).returncode == 2

    # Unreadable file on disk (skip if running as root)
    if os.geteuid() != 0:
        (repo / "a.md").write_text("# OK\n", encoding="utf-8")
        os.chmod(repo / "a.md", 0)
        try:
            assert _run_cli("--root", str(repo)).returncode == 2
        finally:
            os.chmod(repo / "a.md", stat.S_IRUSR | stat.S_IWUSR)

    # --file / --exclude empty or escaping repo root -> fail closed
    assert _run_cli("--root", str(repo), "--file", "").returncode == 2
    assert _run_cli("--root", str(repo), "--file", "../outside.md").returncode == 2
    assert _run_cli("--root", str(repo), "--exclude", "../outside.md").returncode == 2

    # Repo with 0 tracked .md files -> fail closed
    no_md = _init_repo(tmp_path / "nomd", {"code.c": "int x;\n"})
    assert _run_cli("--root", str(no_md)).returncode == 2
    assert _run_cli("HEAD", "--root", str(no_md)).returncode == 2


# --- Contract matrix (c): Exit status of every git child ---------------------------------------------------

@pytest.mark.parametrize("failing_cmd", [
    "rev-parse --show-toplevel",
    "rev-parse --verify",
    "ls-files",
    "ls-tree",
    "cat-file",
])
def test_git_child_nonzero_exit_fails_closed(tmp_path, monkeypatch, failing_cmd):
    repo = _init_repo(tmp_path, {"a.md": "# A\n"})
    real_run = subprocess.run

    def fake_run(cmd, *args, **kwargs):
        joined = " ".join(cmd)
        if failing_cmd in joined:
            return SimpleNamespace(returncode=128, stdout=b"", stderr=b"simulated failure")
        return real_run(cmd, *args, **kwargs)

    monkeypatch.setattr(lc.subprocess, "run", fake_run)
    rev = None if failing_cmd == "ls-files" else "HEAD"
    with pytest.raises(lc.LinkCheckError, match="exited 128"):
        lc.check_links(root=repo, rev=rev)


# --- Contract matrix (e) & (f): Foreign syntax & input states ----------------------------------------------

def test_foreign_syntax_accepted_revisions(tmp_path):
    repo = _init_repo(tmp_path, {"a.md": "# A\n"})
    sha1 = _git(repo, "rev-parse", "HEAD")
    (repo / "a.md").write_text("# A2\n", encoding="utf-8")
    _git(repo, "commit", "-q", "-am", "second")
    branch = _git(repo, "rev-parse", "--abbrev-ref", "HEAD")
    for rev in (sha1, branch, "HEAD", "HEAD~1"):
        res = _run_cli(rev, "--root", str(repo))
        assert res.returncode == 0, f"{rev}: {res.stdout}{res.stderr}"


@pytest.mark.parametrize("bad_rev", [
    "",
    "HEAD@{0}",
    "HEAD^{commit}",
    "HEAD~1..HEAD",
    "HEAD:README.md",
    "^HEAD",
])
def test_foreign_syntax_refused_revisions(tmp_path, bad_rev):
    repo = _init_repo(tmp_path, {"a.md": "# A\n"})
    res = _run_cli(bad_rev, "--root", str(repo))
    assert res.returncode == 2
    assert "ERROR" in res.stderr


def test_foreign_syntax_ls_files_truncated(tmp_path, monkeypatch):
    repo = _init_repo(tmp_path, {"a.md": "# A\n"})
    monkeypatch.setattr(lc, "_run_git", lambda root, args, **kw: b"a.md")  # missing trailing NUL
    with pytest.raises(lc.LinkCheckError, match="cut off"):
        lc._list_tree_files(repo)


def test_foreign_syntax_ls_tree_unexpected_kind_and_gitlink(tmp_path, monkeypatch):
    repo = _init_repo(tmp_path, {"a.md": "# A\n"})
    oid = "a" * 40
    # commit (gitlink) accepted as tracked target, not in blob_oids
    raw_ok = f"100644 blob {oid}\ta.md\x00160000 commit {oid}\tsub\x00".encode()
    monkeypatch.setattr(lc, "_run_git", lambda root, args, **kw: raw_ok)
    files, _, blobs = lc._list_rev_files(repo, oid)
    assert files == {"a.md", "sub"}
    assert blobs == {"a.md": oid}

    # tree entry under -r is unexpected -> refused
    raw_bad = f"040000 tree {oid}\tsub\x00".encode()
    monkeypatch.setattr(lc, "_run_git", lambda root, args, **kw: raw_bad)
    with pytest.raises(lc.LinkCheckError, match="unexpected entry kind"):
        lc._list_rev_files(repo, oid)


@pytest.mark.parametrize("raw_batch, match", [
    (b"deadbeef missing\n", "unexpected header"),
    (f"{'a' * 40} tree 3\nabc\n".encode(), "expected blob"),
    (f"{'a' * 40} blob 10\nabc\n".encode(), "truncated body"),
    (f"{'a' * 40} blob 3\nabcX".encode(), "trailing newline"),
    (f"{'a' * 40} blob 3\nabc\nextra".encode(), "trailing unread"),
])
def test_foreign_syntax_cat_file_batch_states(tmp_path, monkeypatch, raw_batch, match):
    oid = "a" * 40
    monkeypatch.setattr(lc, "_run_git", lambda root, args, **kw: raw_batch)
    with pytest.raises(lc.LinkCheckError, match=match):
        lc._read_rev_blobs(tmp_path, {"a.md": oid}, ["a.md"])


def test_commonmark_destination_ignores_c_calls_and_accepts_titles():
    md = (
        "Call D_80132870[f08](rec, Scene_work, f4E0 cursor) here.\n"
        "Real [link](target.md \"a title\") and [two](other.md 'single').\n"
        "Angle [three](<space file.md> \"t\") and [bad](<a.md> unquoted).\n"
    )
    links = [dest for _, dest in lc.extract_links(md)]
    assert links == ["target.md", "other.md", "space file.md"]


# --- m7-links20afix1: tree mode asks the disk; links over a line end; indented code ----------------------

TREE_FILES = {
    "README.md": "# Home\n[file](target.txt) [dir](d/) [dir2](d) [doc](sub/b.md#b) [tool](run.sh#L1)\n",
    "target.txt": "x\n",
    "run.sh": "#!/bin/sh\n",
    "d/x.txt": "x\n",
    "d/y.txt": "y\n",
    "sub/b.md": "# B\n",
}


def _findings(res: subprocess.CompletedProcess[str]) -> list[str]:
    return [line for line in res.stdout.splitlines() if not line.startswith("linkcheck:")]


def test_tree_mode_deleted_file_target_cli(tmp_path):
    """Finding 1 (the reviewer's probe): a linked non-.md file deleted without staging = exit 1."""
    repo = _init_repo(tmp_path, TREE_FILES)
    res = _run_cli("--root", str(repo))
    assert res.returncode == 0 and "0 dead link(s) in 2 file(s)" in res.stdout, res.stdout + res.stderr

    (repo / "target.txt").unlink()
    assert _git(repo, "status", "--porcelain") == "D target.txt"  # deleted, not staged
    res = _run_cli("--root", str(repo))
    assert res.returncode == 1
    assert _findings(res) == ["NOFILE README.md:2: target.txt"]
    # The revision mode keeps asking its Git tree: the file is in HEAD.
    res = _run_cli("HEAD", "--root", str(repo))
    assert res.returncode == 0 and _findings(res) == []
    # The caller's own form: from the repository root, no --root.
    res = _run_cli(cwd=repo)
    assert res.returncode == 1 and _findings(res) == ["NOFILE README.md:2: target.txt"]

    # A directory standing where the tracked file was is not that file.
    (repo / "target.txt").mkdir()
    res = _run_cli("--root", str(repo))
    assert res.returncode == 1 and _findings(res) == ["NOFILE README.md:2: target.txt"]
    (repo / "target.txt").rmdir()

    # Back on disk: clean again (the finding came from the disk, nothing else).
    (repo / "target.txt").write_text("x\n", encoding="utf-8")
    assert _run_cli("--root", str(repo)).returncode == 0

    # A linked .md target deleted on disk, the checked file named alone: a dead link, never clean.
    (repo / "sub" / "b.md").unlink()
    res = _run_cli("--root", str(repo), "--file", "README.md")
    assert res.returncode == 1 and _findings(res) == ["NOFILE README.md:2: sub/b.md#b"]


def test_tree_mode_deleted_directory_target_cli(tmp_path):
    """Finding 1: a linked directory deleted without staging = exit 1; with one tracked file left it stays."""
    repo = _init_repo(tmp_path, TREE_FILES)

    # Nearest case that must still pass: one of its two tracked files is gone, the directory still holds one.
    (repo / "d" / "x.txt").unlink()
    res = _run_cli("--root", str(repo))
    assert res.returncode == 0 and _findings(res) == [], res.stdout + res.stderr

    # The directory is there but holds no tracked file any more (only a file Git does not know).
    (repo / "d" / "y.txt").unlink()
    (repo / "d" / "untracked.txt").write_text("u\n", encoding="utf-8")
    res = _run_cli("--root", str(repo))
    assert res.returncode == 1
    assert _findings(res) == ["NOFILE README.md:2: d/", "NOFILE README.md:2: d"]

    # The directory deleted whole, nothing staged.
    shutil.rmtree(repo / "d")
    assert _git(repo, "diff", "--cached", "--name-only") == ""
    res = _run_cli("--root", str(repo))
    assert res.returncode == 1
    assert _findings(res) == ["NOFILE README.md:2: d/", "NOFILE README.md:2: d"]
    res = _run_cli("HEAD", "--root", str(repo))
    assert res.returncode == 0 and _findings(res) == []


def test_tree_mode_symlink_and_submodule_targets(tmp_path):
    repo = _init_repo(tmp_path, {"README.md": "# Home\n[l](link.txt) [s](mod) [in](mod/)\n", "real.txt": "x\n"})
    os.symlink("real.txt", repo / "link.txt")
    head = _git(repo, "rev-parse", "HEAD")
    _git(repo, "update-index", "--add", "--cacheinfo", f"160000,{head},mod")
    (repo / "mod").mkdir()
    _git(repo, "add", "link.txt")
    res = _run_cli("--root", str(repo))
    # A tracked symbolic link is there as a link; a submodule is there as its directory.
    assert res.returncode == 0 and _findings(res) == [], res.stdout + res.stderr
    (repo / "mod").rmdir()
    (repo / "link.txt").unlink()
    res = _run_cli("--root", str(repo))
    assert res.returncode == 1
    assert _findings(res) == ["NOFILE README.md:2: link.txt", "NOFILE README.md:2: mod", "NOFILE README.md:2: mod/"]

    # Something that is no directory in the submodule's place (a file, then a link to a directory): not the submodule.
    (repo / "mod").write_text("x\n", encoding="utf-8")
    res = _run_cli("--root", str(repo))
    assert res.returncode == 1
    assert _findings(res) == ["NOFILE README.md:2: link.txt", "NOFILE README.md:2: mod", "NOFILE README.md:2: mod/"]
    (repo / "mod").unlink()
    (repo / "elsewhere").mkdir()
    os.symlink("elsewhere", repo / "mod")
    res = _run_cli("--root", str(repo))
    assert res.returncode == 1
    assert _findings(res) == ["NOFILE README.md:2: link.txt", "NOFILE README.md:2: mod", "NOFILE README.md:2: mod/"]

    # The directory back: the two submodule links are fine again, only the deleted link is left.
    (repo / "mod").unlink()
    (repo / "mod").mkdir()
    res = _run_cli("--root", str(repo))
    assert res.returncode == 1 and _findings(res) == ["NOFILE README.md:2: link.txt"]


@pytest.mark.skipif(os.geteuid() == 0, reason="root reads through any mode")
def test_tree_mode_disk_that_cannot_be_asked_fails_closed(tmp_path):
    repo = _init_repo(tmp_path, TREE_FILES)
    os.chmod(repo / "d", 0)
    try:
        res = _run_cli("--root", str(repo))
        assert res.returncode == 2 and "cannot be looked at on disk" in res.stderr, res.stdout + res.stderr
    finally:
        os.chmod(repo / "d", stat.S_IRWXU)


@pytest.mark.parametrize("raw, match", [
    (b"100644 " + b"a" * 40 + b" 0\ta.md", "cut off"),
    (b"a.md\x00", "record not understood"),
    (b"100644 " + b"a" * 40 + b" 0 a.md\x00", "record not understood"),
    (b"100644 " + b"a" * 39 + b" 0\ta.md\x00", "record not understood"),
    (b"040000 " + b"a" * 40 + b" 0\ta.md\x00", "unexpected mode 040000"),
    (b"100644 " + b"a" * 40 + b" 1\ta\x00" + b"160000 " + b"a" * 40 + b" 2\ta\x00", "two modes"),
])
def test_foreign_syntax_ls_files_records_refused(tmp_path, monkeypatch, raw, match):
    monkeypatch.setattr(lc, "_run_git", lambda root, args, **kw: raw)
    with pytest.raises(lc.LinkCheckError, match=match):
        lc._list_tree_files(tmp_path)


def test_foreign_syntax_ls_files_records_accepted(tmp_path, monkeypatch):
    oid = b"b" * 40
    raw = b"".join([
        b"100644 " + oid + b" 0\ta b.md\x00",
        b"100755 " + oid + b" 0\trun.sh\x00",
        b"120000 " + oid + b" 0\tlink\x00",
        b"160000 " + oid + b" 0\tmod\x00",
        b"100644 " + oid + b" 1\tboth\x00",
        b"100644 " + oid + b" 3\tboth\x00",
        b"100644 " + b"c" * 64 + b" 0\tsha256.md\x00",
    ])
    monkeypatch.setattr(lc, "_run_git", lambda root, args, **kw: raw)
    files, modes = lc._list_tree_files(tmp_path)
    assert files == {"a b.md", "run.sh", "link", "mod", "both", "sha256.md"}
    assert modes == {"a b.md": "100644", "run.sh": "100755", "link": "120000", "mod": "160000",
                     "both": "100644", "sha256.md": "100644"}
    monkeypatch.setattr(lc, "_run_git", lambda root, args, **kw: b"")
    assert lc._list_tree_files(tmp_path) == (set(), {})


MULTILINE_CASES = [
    # (text, the dead links expected: fixed by hand from CommonMark 0.31.2, sections 6.3 and 4.7)
    ("# Home\n[missing](\nmissing.md)\n", ["NOFILE README.md:2: missing.md"]),  # the reviewer's probe
    ("# Home\ntext [mis\nsing](missing.md) more\n", ["NOFILE README.md:2: missing.md"]),
    ("# Home\n\na\nb [missing](missing.md\n\"title\") c\n", ["NOFILE README.md:4: missing.md"]),
    ("# Home\n[missing](\n  <missing.md>\n  'title'\n)\n", ["NOFILE README.md:2: missing.md"]),
    ("# Home\n\n[ref]:\nmissing.md\n", ["NOFILE README.md:3: missing.md"]),
    ("# Home\n\n[ref]:\n   missing.md 'title'\n\n[ok](ok.md)\n", ["NOFILE README.md:3: missing.md"]),
    ("# Home\n- item [missing](\n  missing.md)\n", ["NOFILE README.md:2: missing.md"]),
    ("# Home\n[![shot](missing.png)](ok.md)\n", ["NOFILE README.md:2: missing.png"]),
    ("# Home\n[![shot](\nmissing.png)](\nmissing.md)\n", ["NOFILE README.md:2: missing.md", "NOFILE README.md:2: missing.png"]),
    ("# Home\n[ref]: words [missing](missing.md) here\n", ["NOFILE README.md:2: missing.md"]),
    # Not links (their targets are never looked for): a blank line inside, a line end between "]" and "(",
    # "[" and "](" in two list items, two table rows or across a heading, words where a title must be.
    ("# Home\n[missing](\n\nmissing.md)\n", []),
    ("# Home\n[missing]\n(missing.md)\n", []),
    ("# Home\n- arr[i\n- x](missing.md)\n", []),
    ("# Home\n| a[i |\n| x](missing.md) |\n", []),
    ("# Home\nv[i\n## x](missing.md)\n", []),
    ("# Home\n[missing](missing.md\nwords here)\n", []),
    ("# Home\n`[missing](`\n`missing.md)`\n", []),
]


@pytest.mark.parametrize("case", range(len(MULTILINE_CASES)))
def test_link_over_a_line_end_cli(tmp_path, case):
    """Finding 2: a link whose target stands on the next line is read; a planted missing target is found."""
    text, expected = MULTILINE_CASES[case]
    repo = _init_repo(tmp_path, {"README.md": text, "ok.md": "# OK\n"})
    for args in (("--root", str(repo)), ("HEAD", "--root", str(repo))):
        res = _run_cli(*args)
        assert sorted(_findings(res)) == sorted(expected), (text, res.stdout, res.stderr)
        assert res.returncode == (1 if expected else 0)
    if expected:
        # The same text with the target there: clean (the finding is about the target, not the form).
        for name in ("missing.md", "missing.png"):
            (repo / name).write_text("# M\n", encoding="utf-8")
        _git(repo, "add", "-A")
        res = _run_cli("--root", str(repo))
        assert res.returncode == 0 and _findings(res) == [], (text, res.stdout, res.stderr)


INDENTED_CASES = [
    # Indented code (CommonMark 4.4): left out.
    ("# Home\n    [code](missing.md)\n", []),  # the reviewer's probe
    ("# Home\n\n    [code](missing.md)\n", []),
    ("# Home\n\ntext\n\n\t[code](missing.md)\n", []),
    ("# Home\n\ntext\n\n    first\n\n    [code](missing.md)\n      [more](missing2.md)\n", []),
    ("Title\n=====\n    [code](missing.md)\n", []),
    ("# Home\n```\nfenced\n```\n    [code](missing.md)\n", []),
    ("# Home\n\n- item\n\ntext\n\n    [code](missing.md)\n", []),
    ("# Home\n\n    <a id=\"x\"></a>\n\n[self](#x)\n", ["NOANCHOR README.md:5: #x"]),
    # The nearest cases that must still be refused: three columns, a paragraph's continuation line,
    # a list item's indented paragraph (the reviewer's question), text right after the code block.
    ("# Home\n\n   [live](missing.md)\n", ["NOFILE README.md:3: missing.md"]),
    ("# Home\n\ntext\n    [live](missing.md)\n", ["NOFILE README.md:4: missing.md"]),
    ("# Home\n\n- item\n\n    [live](missing.md)\n", ["NOFILE README.md:5: missing.md"]),
    ("# Home\n\n1. item\n\n   [live](missing.md)\n\n    still [live](missing2.md)\n",
     ["NOFILE README.md:5: missing.md", "NOFILE README.md:7: missing2.md"]),
    ("# Home\n\n- item\n  - inner\n\n      [live](missing.md)\n\n  [live](missing2.md)\n",
     ["NOFILE README.md:6: missing.md", "NOFILE README.md:8: missing2.md"]),
    ("# Home\n\n- item\n    [live](missing.md)\n", ["NOFILE README.md:4: missing.md"]),
    ("# Home\n\n    code\n[live](missing.md)\n", ["NOFILE README.md:4: missing.md"]),
    ("# Home\n\n    code\n\n[live](missing.md)\n", ["NOFILE README.md:5: missing.md"]),
    ("# Home\n\n> quote\n>     [live](missing.md)\n", ["NOFILE README.md:4: missing.md"]),
]


@pytest.mark.parametrize("case", range(len(INDENTED_CASES)))
def test_indented_code_left_out_list_items_checked_cli(tmp_path, case):
    """Finding 3: indented code is left out; a link in a list item's indented paragraph is still checked."""
    text, expected = INDENTED_CASES[case]
    repo = _init_repo(tmp_path, {"README.md": text})
    for args in (("--root", str(repo)), ("HEAD", "--root", str(repo))):
        res = _run_cli(*args)
        assert _findings(res) == expected, (text, res.stdout, res.stderr)
        assert res.returncode == (1 if expected else 0)


def test_live_lines_keep_every_line_of_a_real_list_document():
    """Input copied from a real caller document (docs/lane-rules.md, the Coder rules list): no line is left out."""
    text = (ROOT / "docs" / "lane-rules.md").read_text(encoding="utf-8")
    start = text.index("## Coder rules")
    part = text[start:text.index("### Sound experiments", start)]
    assert part.count("\n  ") > 50  # the list items' continuation lines are there
    kept = [line for _, line in lc._iter_live_lines(part)]
    assert kept == part.splitlines()


# --- m7-links20afix1: the reviewer's questions, tried with random input (fixed seeds) ------------------

def _rand_tree(rng):
    """Random tracked files in up to three levels of directories; returns (files, dirs)."""
    files, dirs = [], []
    for d in range(rng.randint(2, 4)):
        top = f"d{d}"
        dirs.append(top)
        for f in range(rng.randint(1, 3)):
            files.append(f"{top}/f{f}.{rng.choice(['txt', 'sh', 'png', 'md'])}")
        for s in range(rng.randint(0, 2)):
            sub = f"{top}/s{s}"
            dirs.append(sub)
            for f in range(rng.randint(1, 2)):
                files.append(f"{sub}/g{f}.txt")
            if rng.random() < 0.4:
                dirs.append(f"{sub}/deep")
                files.append(f"{sub}/deep/h.txt")
    files += [f"top{n}.txt" for n in range(rng.randint(1, 3))]
    return files, dirs


@pytest.mark.parametrize("seed", range(12))
def test_random_deletions_tree_mode_twin_cli(tmp_path, seed):
    """Definition: the working tree mode reports a link exactly when its target is not on disk as a tracked
    file (or a directory with no tracked file left on disk); the revision mode, same input, reports nothing.
    The expected side is a model kept by hand of what each step did, never a look at the disk or the tool."""
    import random
    rng = random.Random(seed)
    files, dirs = _rand_tree(rng)
    targets = files + dirs + [d + "/" for d in dirs]
    rng.shuffle(targets)
    readme = "# Home\n\n" + "".join(f"[t]({t})\n\n" for t in targets)
    line_of = {t: 3 + 2 * n for n, t in enumerate(targets)}
    repo = _init_repo(tmp_path, {"README.md": readme, **{f: "# F\n" for f in files}})
    alive = set(files)   # tracked and on disk as a file
    gone_from_index: set[str] = set()
    steps = []
    for _ in range(rng.randint(1, 6)):
        kind = rng.choice(["rm_file", "rm_dir", "git_rm", "file_to_dir", "dir_to_file", "untracked", "back"])
        if kind == "rm_file" and alive:
            f = rng.choice(sorted(alive))
            (repo / f).unlink()
            alive.discard(f)
        elif kind == "rm_dir":
            d = rng.choice(dirs)
            if (repo / d).is_dir():
                shutil.rmtree(repo / d)
            alive -= {f for f in alive if f.startswith(d + "/")}
        elif kind == "git_rm" and alive:
            f = rng.choice(sorted(alive))
            _git(repo, "rm", "-q", "--cached", f)   # staged deletion, the file stays on disk: no tracked file
            alive.discard(f)
            gone_from_index.add(f)
        elif kind == "file_to_dir" and alive:
            f = rng.choice(sorted(alive))
            (repo / f).unlink()
            (repo / f).mkdir()
            alive.discard(f)
        elif kind == "dir_to_file":
            d = rng.choice(dirs)
            if (repo / d).is_dir():
                shutil.rmtree(repo / d)
                (repo / d).write_text("now a file\n", encoding="utf-8")
            alive -= {f for f in alive if f.startswith(d + "/")}
        elif kind == "untracked":
            d = rng.choice(dirs)
            if (repo / d).is_dir():
                (repo / d / "untracked.txt").write_text("u\n", encoding="utf-8")
        elif kind == "back":
            dead = sorted(set(files) - alive - gone_from_index)
            if dead:
                f = rng.choice(dead)
                p = repo / f
                # Only where the way to it is still directories: then the tracked file is back.
                if p.is_dir() and not any(p.iterdir()):
                    p.rmdir()
                if not p.exists() and all(not q.is_file() for q in p.parents):
                    p.parent.mkdir(parents=True, exist_ok=True)
                    p.write_text("# F\n", encoding="utf-8")
                    alive.add(f)
        steps.append(kind)

    def dead(t: str) -> bool:
        if t in files:
            return t not in alive
        return not any(f.startswith(t.rstrip("/") + "/") for f in alive)

    expected = sorted(f"NOFILE README.md:{line_of[t]}: {t}" for t in targets if dead(t))
    assert _git(repo, "rev-parse", "HEAD")  # nothing was committed after the first commit
    res = _run_cli("--root", str(repo), "--file", "README.md")
    assert sorted(_findings(res)) == expected, (seed, steps, res.stdout, res.stderr)
    assert res.returncode == (1 if expected else 0), (seed, steps, res.stdout, res.stderr)
    # The twin: the same links read in the revision, where every target still is.
    res = _run_cli("HEAD", "--root", str(repo), "--file", "README.md")
    assert res.returncode == 0 and _findings(res) == [], (seed, steps, res.stdout, res.stderr)


def _rand_list_document(rng):
    """A random document of paragraphs, lists (nested, any marker, lazy and indented continuation lines),
    fenced and indented code. Returns (text, expected findings): which links are live is known from how
    each block was built (CommonMark 0.31.2, 4.4 and 5.2), not from the tool."""
    lines: list[str] = ["# Home", ""]
    expected: list[str] = []
    count = [0]

    def link(live: bool) -> str:
        count[0] += 1
        name = f"missing{count[0]}.md"
        if live:
            expected.append(name)
        return f"[x]({name})"

    def put(text: str, live: bool) -> None:
        dest = link(live)
        lines.append(text.replace("@", dest))
        if live:
            expected[-1] = f"NOFILE README.md:{len(lines)}: {expected[-1]}"

    for _ in range(rng.randint(3, 8)):
        kind = rng.choice(["para", "list", "list", "list", "code", "fence", "heading_code"])
        if kind == "para":
            put(" " * rng.randint(0, 3) + "text @ more", True)
            if rng.random() < 0.5:
                put(" " * rng.randint(0, 9) + "continued @", True)   # a paragraph's continuation, any indent
            lines.append("")
        elif kind == "list":
            lead = rng.randint(0, 3)
            for _item in range(rng.randint(1, 3)):
                marker = rng.choice(["-", "*", "+", "1.", "12)", "3."])
                gap = rng.randint(1, 4)
                offset = lead + len(marker) + gap
                put(" " * lead + marker + " " * gap + "item @", True)
                if rng.random() < 0.5:
                    put(" " * rng.randint(0, offset + 5) + "lazy @", True)   # no blank line before: the item's paragraph
                if rng.random() < 0.6:
                    lines.append("")
                    put(" " * (offset + rng.randint(0, 3)) + "indented paragraph @", True)
                if rng.random() < 0.4:
                    inner = rng.choice(["-", "*", "1."])
                    put(" " * offset + inner + " inner @", True)
                    lines.append("")
                    put(" " * (offset + len(inner) + 1 + rng.randint(0, 3)) + "inner paragraph @", True)
                    if rng.random() < 0.5:
                        lines.append("")
                        put(" " * (offset + rng.randint(0, 3)) + "outer again @", True)
                if rng.random() < 0.5:
                    lines.append("")
            if lines[-1] != "":
                lines.append("")
            put("after the list @", True)   # not indented, after a blank line: the list is over
            lines.append("")
        elif kind == "code":
            for _row in range(rng.randint(1, 3)):
                put(rng.choice(["    ", "\t", "      ", "  \t"]) + "code @", False)
                if rng.random() < 0.3:
                    lines.append("")
            if lines[-1] != "":
                lines.append("")
        elif kind == "fence":
            fence = rng.choice(["```", "~~~", "````"])
            lines.append(fence)
            put("fenced @", False)
            put("    fenced deep @", False)
            lines.append(fence)
            lines.append("")
        else:
            lines.append("## Head")
            put("    code right under a heading @", False)
            lines.append("")
    return "\n".join(lines) + "\n", expected


def test_random_list_documents_twin_cli(tmp_path):
    """Definition: a link in a list item (its first line, a lazy line, an indented paragraph, an inner item)
    or in a paragraph is always checked; a link in indented or fenced code never. 150 random documents,
    one run of the real CLI in each mode, every document's findings compared with how it was built."""
    import random
    docs = {}
    expected: dict[str, list[str]] = {}
    live = code = 0
    for seed in range(150):
        text, want = _rand_list_document(random.Random(1000 + seed))
        name = f"doc{seed:03d}/README.md"
        docs[name] = text
        expected[name] = [w.replace("README.md", name, 1) for w in want]
        live += len(want)
        code += text.count("](missing") - len(want)
    assert live > 1000 and code > 200   # both kinds are really there (no empty comparison)
    repo = _init_repo(tmp_path, docs)
    for args in (("--root", str(repo)), ("HEAD", "--root", str(repo))):
        res = _run_cli(*args)
        got: dict[str, list[str]] = {name: [] for name in docs}
        for line in _findings(res):
            got[line.split(" ", 1)[1].split(":", 1)[0]].append(line)
        for name in sorted(docs):   # the first differing document is printed whole
            assert got[name] == expected[name], (name, docs[name], got[name], expected[name])
        assert res.returncode == 1
        assert f"linkcheck: {live} dead link(s) in 150 file(s)" in res.stdout
