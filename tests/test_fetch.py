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


@pytest.fixture
def fake_fetch(tmp_path, monkeypatch):
    """Only invented payloads and URLs; never contact a real download service."""
    import hashlib
    import json

    payload = b"synthetic tool payload\n"
    tools = [
        {"name": name, "kind": "file", "url": f"https://example.invalid/{name}",
         "sha256": hashlib.sha256(payload).hexdigest(), **extra}
        for name, extra in [("player-tool", {}), ("psyq-sigs", {"optional": "census"})]
    ]
    lock = tmp_path / "tools.lock"
    lock.write_text(json.dumps({"tools": tools}))
    monkeypatch.setattr(fetch, "LOCK", lock)
    monkeypatch.setattr(fetch, "BIN", tmp_path / "bin")
    monkeypatch.setattr(fetch, "CACHE", fetch.BIN / ".cache")
    requested = []

    def download(url, dest):
        requested.append(url)
        dest.write_bytes(payload)

    monkeypatch.setattr(fetch, "download", download)
    return requested, tools


def test_default_fetch_skips_psyq_sigs_url(fake_fetch, monkeypatch):
    requested, tools = fake_fetch
    monkeypatch.setattr(sys, "argv", ["fetch.py"])
    assert fetch.main() == 0
    assert requested == [tools[0]["url"]]
    assert not (fetch.BIN / "psyq-sigs").exists()


def test_census_fetch_requests_psyq_sigs_url(fake_fetch, monkeypatch):
    import json

    requested, tools = fake_fetch
    monkeypatch.setattr(sys, "argv", ["fetch.py", "--census"])
    assert fetch.main() == 0
    assert requested == [tool["url"] for tool in tools]
    assert (fetch.BIN / "psyq-sigs").read_bytes() == b"synthetic tool payload\n"
    # Lock maintenance still includes optional entries without --census.
    tools[1].pop("sha256")
    fetch.LOCK.write_text(json.dumps({"tools": tools}))
    monkeypatch.setattr(sys, "argv", ["fetch.py", "--update-lock"])
    assert fetch.main() == 0
    assert json.loads(fetch.LOCK.read_text())["tools"][1]["sha256"]


def test_census_fetch_refuses_wrong_sha256(fake_fetch, monkeypatch):
    import json

    requested, tools = fake_fetch
    tools[1]["sha256"] = "0" * 64
    fetch.LOCK.write_text(json.dumps({"tools": tools}))
    monkeypatch.setattr(sys, "argv", ["fetch.py", "--census"])
    with pytest.raises(SystemExit, match="sha256 mismatch for psyq-sigs"):
        fetch.main()
    assert requested == [tool["url"] for tool in tools]
    assert not (fetch.BIN / "psyq-sigs").exists()
    assert not (fetch.CACHE / "psyq-sigs").exists()


def test_missing_census_archive_names_tools_census(tmp_path):
    import psyq_sigs

    with pytest.raises(SystemExit, match="make tools-census") as exc:
        psyq_sigs.load_entries(tmp_path / "missing")
    assert "\n" not in str(exc.value)

    import subprocess

    result = subprocess.run(
        [sys.executable, str(Path(fetch.ROOT) / "tools/psyq_detect.py"),
         "--sigs-dir", str(tmp_path / "missing")], capture_output=True, text=True)
    assert result.returncode == 1
    assert result.stdout == ""
    assert len(result.stderr.splitlines()) == 1
    assert "make tools-census" in result.stderr


def test_update_lock_skips_pinned_optional_url(fake_fetch, monkeypatch):
    requested, tools = fake_fetch
    monkeypatch.setattr(sys, "argv", ["fetch.py", "--update-lock"])
    assert fetch.main() == 0
    assert requested == [tools[0]["url"]]
    assert not (fetch.BIN / "psyq-sigs").exists()
    assert not (fetch.BIN / ".psyq-sigs.sha256").exists()


@pytest.mark.parametrize("census", [False, True])
def test_update_lock_pins_optional_but_only_census_installs(fake_fetch, monkeypatch, census):
    import json

    requested, tools = fake_fetch
    expected = tools[1].pop("sha256")
    fetch.LOCK.write_text(json.dumps({"tools": tools}))
    monkeypatch.setattr(sys, "argv", ["fetch.py", "--update-lock"] + (["--census"] if census else []))
    assert fetch.main() == 0
    assert requested == [tool["url"] for tool in tools]
    assert json.loads(fetch.LOCK.read_text())["tools"][1]["sha256"] == expected
    assert (fetch.BIN / "psyq-sigs").exists() == census
    assert (fetch.BIN / ".psyq-sigs.sha256").exists() == census
    # Once pinned, maintenance alone must skip it, even with its archive cached.
    monkeypatch.setattr(sys, "argv", ["fetch.py", "--update-lock"])
    assert fetch.main() == 0
    assert requested == [tool["url"] for tool in tools]
