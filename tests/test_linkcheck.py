"""Tests for tools/linkcheck.py (planted dead links, GitHub slug rules, and contract matrix rows a-f)."""
from __future__ import annotations

import os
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
