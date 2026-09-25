"""Tests for tools/fetch.py's strip_top_dir archive extraction, built entirely on synthetic
in-memory tar archives (no real tool downloads, no game data)."""
import io
import sys
import tarfile
from pathlib import Path

import pytest

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))
import fetch  # noqa: E402


def make_tar_gz(path: Path, members: list) -> None:
    """`members`: [(name, kind, content_or_linkname), ...]. kind is "dir", "file", or "sym"."""
    with tarfile.open(path, "w:gz") as tar:
        for name, kind, payload in members:
            info = tarfile.TarInfo(name)
            if kind == "dir":
                info.type = tarfile.DIRTYPE
                info.mode = 0o755
                tar.addfile(info)
            elif kind == "file":
                data = payload.encode()
                info.size = len(data)
                tar.addfile(info, io.BytesIO(data))
            elif kind == "sym":
                info.type = tarfile.SYMTYPE
                info.linkname = payload
                tar.addfile(info)
            else:
                raise ValueError(kind)


def test_strip_top_dir_extracts_files_at_their_stripped_relative_path(tmp_path, monkeypatch):
    archive = tmp_path / "good.tar.gz"
    make_tar_gz(archive, [
        ("top", "dir", None),
        ("top/README.md", "file", "hello"),
        ("top/sub", "dir", None),
        ("top/sub/nested.txt", "file", "world"),
    ])
    monkeypatch.setattr(fetch, "BIN", tmp_path / "bin")
    fetch.BIN.mkdir()

    fetch.install({"name": "good-tool", "kind": "tar.gz", "strip_top_dir": True}, archive)

    target = fetch.BIN / "good-tool"
    assert (target / "README.md").read_text() == "hello"
    assert (target / "sub" / "nested.txt").read_text() == "world"
    assert not (target / "top").exists()  # the top-level directory itself must not survive


def test_strip_top_dir_rejects_a_parent_escaping_symlink(tmp_path, monkeypatch):
    # a member "top/link" -> ".." resolves harmlessly inside the extraction root at its ORIGINAL
    # (pre-strip) location, but a naive extract-then-move would relocate the still-unresolved link
    # file to "link" -> ".." at the install root, which now points at the root's own PARENT --
    # exactly the escape psyq-r1-review.md finding 6 describes. The fix strips member paths before
    # extraction, so tarfile's own containment filter validates the real final location and must
    # reject this archive outright, not silently extract an escaping symlink.
    archive = tmp_path / "evil.tar.gz"
    make_tar_gz(archive, [
        ("top", "dir", None),
        ("top/safe.txt", "file", "hello"),
        ("top/link", "sym", ".."),
    ])
    monkeypatch.setattr(fetch, "BIN", tmp_path / "bin")
    fetch.BIN.mkdir()

    with pytest.raises(tarfile.FilterError):
        fetch.install({"name": "evil-tool", "kind": "tar.gz", "strip_top_dir": True}, archive)

    # nothing escaped: no symlink was left behind outside (or even inside) the install root
    assert not (fetch.BIN / "link").exists()
    assert not (fetch.BIN.parent / "link").exists()


def test_strip_top_dir_rejects_multiple_top_level_entries(tmp_path, monkeypatch):
    archive = tmp_path / "multi.tar.gz"
    make_tar_gz(archive, [
        ("top1", "dir", None),
        ("top1/a.txt", "file", "a"),
        ("top2", "dir", None),
        ("top2/b.txt", "file", "b"),
    ])
    monkeypatch.setattr(fetch, "BIN", tmp_path / "bin")
    fetch.BIN.mkdir()

    with pytest.raises(ValueError, match="top-level"):
        fetch.install({"name": "multi-tool", "kind": "tar.gz", "strip_top_dir": True}, archive)


def test_no_strip_top_dir_extracts_as_is(tmp_path, monkeypatch):
    archive = tmp_path / "plain.tar.gz"
    make_tar_gz(archive, [("a.txt", "file", "hello")])
    monkeypatch.setattr(fetch, "BIN", tmp_path / "bin")
    fetch.BIN.mkdir()

    fetch.install({"name": "plain-tool", "kind": "tar.gz"}, archive)

    assert (fetch.BIN / "plain-tool" / "a.txt").read_text() == "hello"
