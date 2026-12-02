"""The binutils readers' scratch (m7-wincfg1fix1): gen_syms.run_listing's @file and closure's extracted archive members go to managed
scratch (tools/mml_temp.py, under MML_TMPDIR), never to the system temp dir, and are removed on success and on failure. No MinGW needed:
the nm/objdump call and the object parse are stubbed."""

import subprocess
import sys
import tempfile
from pathlib import Path
from types import SimpleNamespace

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
sys.path.insert(0, str(ROOT / "tools" / "pc"))
import closure  # noqa: E402
import gen_syms  # noqa: E402


@pytest.fixture
def roots(tmp_path, monkeypatch):
    """(managed root, sentinel system temp dir): MML_TMPDIR points to the first, tempfile's default dir to the second."""
    managed, system = tmp_path / "managed", tmp_path / "system"
    system.mkdir()
    monkeypatch.setenv("MML_TMPDIR", str(managed))
    monkeypatch.setattr(tempfile, "tempdir", str(system))
    return managed.resolve(), system


def leftovers(managed):
    return sorted(p.name for p in managed.iterdir() if p.name.startswith("mml-")) if managed.exists() else []


def test_the_listing_response_file_is_managed_scratch_and_removed(roots, monkeypatch):
    managed, system = roots
    seen = {}

    def fake_run(cmd, **kw):
        rsp = Path(cmd[-1][1:])
        seen["rsp"], seen["text"] = rsp, rsp.read_text()
        return subprocess.CompletedProcess(cmd, 0, "listing\n", "")

    monkeypatch.setattr(subprocess, "run", fake_run)
    assert gen_syms.run_listing(["nm", "-f", "sysv"], ["a.o", "b c.o"]) == "listing\n"
    assert seen["rsp"].is_relative_to(managed)
    assert seen["text"] == '"a.o"\n"b c.o"\n'
    assert not seen["rsp"].exists() and leftovers(managed) == []
    assert list(system.iterdir()) == []


def test_the_listing_response_file_is_removed_when_the_tool_cannot_start(roots, monkeypatch):
    managed, system = roots

    def fake_run(cmd, **kw):
        assert Path(cmd[-1][1:]).is_relative_to(managed)
        raise FileNotFoundError(2, "No such file or directory")

    monkeypatch.setattr(subprocess, "run", fake_run)
    with pytest.raises(gen_syms.GenError):
        gen_syms.run_listing(["x86_64-w64-mingw32-nm"], ["a.o"])
    assert leftovers(managed) == [] and list(system.iterdir()) == []


def test_closure_extracts_archive_members_to_managed_scratch_and_removes_them(roots, monkeypatch, tmp_path):
    managed, system = roots
    seen = []

    def fake_parse(named, tools):
        for _, path in named:
            seen.append((Path(path), Path(path).read_bytes()))
        return [SimpleNamespace(defs={f"d{i}": 0}) for i, _ in enumerate(named)]

    monkeypatch.setattr(closure, "parse_objects_binutils", fake_parse)
    ovl = tmp_path / "st01.o"
    ovl.write_bytes(b"ovl")
    members, rt_defs = closure.members_binutils([("a.o", b"A"), ("a.o", b"B")], ["main", "main"], ["st01"], [ovl],
                                                [("r.o", b"R")], "x86_64-w64-mingw32-")
    extracted = [(p, d) for p, d in seen if p != ovl]
    assert [d for _, d in extracted] == [b"A", b"B", b"R"]
    assert all(p.is_relative_to(managed) for p, _ in extracted)
    assert [(n, s) for n, s, _ in members] == [("a.o", "main"), ("a.o", "main"), ("st01.o", "st01")] and rt_defs == {"d0"}
    assert leftovers(managed) == [] and list(system.iterdir()) == []


def test_closure_removes_the_extracted_members_when_the_parse_fails(roots, monkeypatch):
    managed, system = roots

    def fake_parse(named, tools):
        assert all(Path(p).is_relative_to(managed) for _, p in named)
        raise closure.SetupError("nm failed")

    monkeypatch.setattr(closure, "parse_objects_binutils", fake_parse)
    with pytest.raises(closure.SetupError):
        closure.members_binutils([("a.o", b"A")], ["main"], [], [], [], "")
    assert leftovers(managed) == [] and list(system.iterdir()) == []
