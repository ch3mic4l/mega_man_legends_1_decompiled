"""tools/build_arc.py on synthetic archives (no game data), plus the real archive set's shape."""
import concurrent.futures
import hashlib
import os
import struct
import sys
from pathlib import Path

import pytest
import yaml

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
import build_arc  # noqa: E402
import mmlarc  # noqa: E402

HDR = mmlarc.HEADER_SIZE
VRAM = 0x80100000


def chunk_header(ctype, size, sectors, param, path=b"..\\X.BIN"):
    buf = bytearray(HDR)
    struct.pack_into("<IIII", buf, 0, ctype, size, sectors, param)
    buf[mmlarc.PATH_OFFSET:mmlarc.PATH_OFFSET + len(path) + 1] = path + b"\0"
    return bytes(buf)


def code_chunk(payload, size=None):
    return chunk_header(0, len(payload) - 3 if size is None else size, 1 + len(payload) // HDR, VRAM) + payload


def data_chunk(payload):
    return chunk_header(3, len(payload), 1 + len(payload) // HDR, 0, b"..\\D.DAT") + payload


SENTINEL = chunk_header(mmlarc.SENTINEL_TYPE, 0, 0, 0, b"")
CODE = bytes(range(256)) * 16         # 2 sectors
DATA = b"\xaa\xbb" * 1024


def unit(uid, archives):
    return {"id": uid, "kind": "stage", "vram": f"{VRAM:#x}", "size": len(CODE), "sha1": "0" * 40,
            "archives": [{"archive": a, "chunk": c} for a, c in archives]}


@pytest.fixture
def tree(tmp_path, monkeypatch):
    """Two archives holding the same overlay (chunk 1 of ST99, chunk 0 of ST99B) plus one without code."""
    monkeypatch.setattr(build_arc, "ROOT", tmp_path)
    dat = build_arc.archive_dir("us")
    dat.mkdir(parents=True)
    (dat / "ST99.BIN").write_bytes(data_chunk(DATA) + code_chunk(CODE) + SENTINEL)
    (dat / "ST99B.BIN").write_bytes(code_chunk(CODE) + data_chunk(DATA) + SENTINEL)
    (dat / "PLAIN.BIN").write_bytes(data_chunk(DATA) + SENTINEL)
    cfg = tmp_path / "config"
    cfg.mkdir()
    (cfg / "overlays.us.yaml").write_text(yaml.safe_dump(
        {"units": [unit("st99", [("ST99.BIN", 1), ("ST99B.BIN", 0)])]}))
    return tmp_path


def originals(tree):
    dat = build_arc.archive_dir("us")
    return {p.name: p.read_bytes() for p in dat.glob("*.BIN")}


def test_code_chunks_lists_every_archive_entry_of_a_unit(tree):
    chunks = build_arc.code_chunks("us")
    assert {a: sorted(s) for a, s in chunks.items()} == {"ST99.BIN": [1], "ST99B.BIN": [0]}
    assert chunks["ST99.BIN"][1]["id"] == chunks["ST99B.BIN"][0]["id"] == "st99"
    assert build_arc.all_archives("us") == ["PLAIN.BIN", "ST99.BIN", "ST99B.BIN"]


def test_unpack_leaves_out_the_code_chunks_data_only(tree):
    build_arc.unpack_one("us", "ST99.BIN")
    files = sorted(p.name for p in build_arc.arc_dir("us", "ST99.BIN").iterdir())
    assert files == ["chunk_0000.bin", "manifest.yaml"]          # the data chunk; chunk 1 (code) has no file
    assert (build_arc.arc_dir("us", "ST99.BIN") / "chunk_0000.bin").read_bytes() == DATA
    manifest = yaml.safe_load(build_arc.manifest_path("us", "ST99.BIN").read_text())
    assert manifest["chunks"][1]["payload_file"] == "chunk_0001.bin"    # still described, just not stored
    assert not any(CODE[:64] in p.read_bytes() for p in build_arc.arc_dir("us", "ST99.BIN").iterdir())


def test_pack_with_the_payload_rebuilds_every_archive_byte_identically(tree):
    for name in build_arc.all_archives("us"):
        build_arc.unpack_one("us", name)
    orig = originals(tree)
    for name, payloads in {"ST99.BIN": {1: CODE}, "ST99B.BIN": {0: CODE}, "PLAIN.BIN": {}}.items():
        assert build_arc.pack_archive("us", name, payloads) == orig[name], name


def test_pack_takes_the_code_from_the_payload_not_from_the_extracted_archive(tree):
    build_arc.unpack_one("us", "ST99.BIN")
    other = bytes(reversed(CODE))
    rebuilt = build_arc.pack_archive("us", "ST99.BIN", {1: other})
    assert rebuilt != originals(tree)["ST99.BIN"]
    assert other in rebuilt and CODE not in rebuilt


def test_pack_fails_loudly_on_a_payload_of_the_wrong_size(tree):
    build_arc.unpack_one("us", "ST99.BIN")
    for bad in (CODE[:-HDR], CODE + b"\0" * HDR, CODE[:-1]):
        with pytest.raises(ValueError, match=r"ST99\.BIN chunk 1 \(st99\).*resize"):
            build_arc.pack_archive("us", "ST99.BIN", {1: bad})


def test_pack_checks_the_header_describes_the_payload(tree):
    (build_arc.archive_dir("us") / "ST99.BIN").write_bytes(
        data_chunk(DATA) + code_chunk(CODE, size=len(CODE) - HDR - 1) + SENTINEL)
    build_arc.unpack_one("us", "ST99.BIN")
    with pytest.raises(ValueError, match=r"header says size"):
        build_arc.pack_archive("us", "ST99.BIN", {1: CODE})


def test_pack_requires_exactly_the_code_chunks_of_the_inventory(tree):
    build_arc.unpack_one("us", "ST99.BIN")
    build_arc.unpack_one("us", "PLAIN.BIN")
    with pytest.raises(ValueError, match="missing \\[1\\]"):
        build_arc.pack_archive("us", "ST99.BIN", {})
    with pytest.raises(ValueError, match="not code chunks \\[0\\]"):
        build_arc.pack_archive("us", "ST99.BIN", {0: DATA, 1: CODE})
    with pytest.raises(ValueError, match="not code chunks"):
        build_arc.pack_archive("us", "PLAIN.BIN", {0: CODE})


def set_inventory(tree, archives):
    (tree / "config" / "overlays.us.yaml").write_text(yaml.safe_dump({"units": [unit("st99", archives)]}))


def test_pack_rejects_a_code_slot_that_is_the_sentinel(tree):
    build_arc.unpack_one("us", "ST99.BIN")
    set_inventory(tree, [("ST99.BIN", 2)])                      # chunk 2 is the sentinel: no payload behind it
    with pytest.raises(ValueError, match=r"ST99\.BIN chunk 2 \(st99\).*no payload"):
        build_arc.pack_archive("us", "ST99.BIN", {2: CODE})


def test_pack_rejects_a_code_slot_past_the_end_of_the_manifest(tree):
    build_arc.unpack_one("us", "ST99.BIN")
    set_inventory(tree, [("ST99.BIN", 7)])
    with pytest.raises(ValueError, match=r"ST99\.BIN chunk 7 \(st99\).*3 chunks"):
        build_arc.pack_archive("us", "ST99.BIN", {7: CODE})


def test_pack_rejects_a_code_slot_that_is_a_data_chunk_even_when_the_others_are_fine(tree):
    build_arc.unpack_one("us", "ST99.BIN")
    set_inventory(tree, [("ST99.BIN", 0), ("ST99.BIN", 1)])     # chunk 0 is data; chunk 1 is real code
    with pytest.raises(ValueError, match=r"chunk 0 .*expected type 0"):
        build_arc.pack_archive("us", "ST99.BIN", {0: CODE, 1: CODE})


def test_pack_rejects_two_code_slots_sharing_a_payload_file(tree):
    (build_arc.archive_dir("us") / "ST99.BIN").write_bytes(code_chunk(CODE) + code_chunk(CODE) + SENTINEL)
    build_arc.unpack_one("us", "ST99.BIN")
    set_inventory(tree, [("ST99.BIN", 0), ("ST99.BIN", 1)])
    path = build_arc.manifest_path("us", "ST99.BIN")
    manifest = yaml.safe_load(path.read_text())
    manifest["chunks"][1]["payload_file"] = manifest["chunks"][0]["payload_file"]
    path.write_text(yaml.safe_dump(manifest, sort_keys=False))
    with pytest.raises(ValueError, match=r"also another code chunk's"):
        build_arc.pack_archive("us", "ST99.BIN", {0: CODE, 1: CODE})


def test_pack_rejects_a_data_chunk_that_shares_a_code_chunks_payload_file(tree):
    build_arc.unpack_one("us", "ST99.BIN")
    path = build_arc.manifest_path("us", "ST99.BIN")
    manifest = yaml.safe_load(path.read_text())
    manifest["chunks"][0]["payload_file"] = manifest["chunks"][1]["payload_file"]   # the payload would go unused
    path.write_text(yaml.safe_dump(manifest, sort_keys=False))
    with pytest.raises(ValueError, match="another chunk refers to it too"):
        build_arc.pack_archive("us", "ST99.BIN", {1: CODE})


def test_unpack_rejects_a_code_chunk_that_is_not_type_0(tree):
    (build_arc.archive_dir("us") / "ST99.BIN").write_bytes(data_chunk(DATA) + data_chunk(DATA) + SENTINEL)
    with pytest.raises(ValueError, match="chunk 1 is listed as code"):
        build_arc.unpack_one("us", "ST99.BIN")


def test_pack_rejects_a_chunk_at_another_load_address(tree):
    (build_arc.archive_dir("us") / "ST99.BIN").write_bytes(
        data_chunk(DATA) + chunk_header(0, len(CODE), 3, 0x800D8800) + CODE + SENTINEL)
    build_arc.unpack_one("us", "ST99.BIN")
    with pytest.raises(ValueError, match="load address"):
        build_arc.pack_archive("us", "ST99.BIN", {1: CODE})


def test_ensure_unpacked_is_incremental(tree, monkeypatch):
    monkeypatch.setattr(concurrent.futures, "ProcessPoolExecutor", concurrent.futures.ThreadPoolExecutor)
    names = build_arc.all_archives("us")
    assert build_arc.ensure_unpacked("us", names) == names
    assert build_arc.ensure_unpacked("us", names) == []
    src = build_arc.archive_dir("us") / "PLAIN.BIN"
    future = build_arc.manifest_path("us", "PLAIN.BIN").stat().st_mtime + 10
    os.utime(src, (future, future))
    assert build_arc.ensure_unpacked("us", names) == ["PLAIN.BIN"]
    os.utime(tree / "config" / "overlays.us.yaml", (future + 10, future + 10))   # decides the left-out chunks
    assert build_arc.ensure_unpacked("us", names) == names


def test_a_missing_or_truncated_cached_data_file_makes_the_unpack_stale_and_it_is_restored(tree, monkeypatch):
    monkeypatch.setattr(concurrent.futures, "ProcessPoolExecutor", concurrent.futures.ThreadPoolExecutor)
    names = build_arc.all_archives("us")
    build_arc.ensure_unpacked("us", names)
    cached = build_arc.arc_dir("us", "ST99.BIN") / "chunk_0000.bin"
    cached.unlink()                                             # manifest kept, newest file in the directory
    assert build_arc.is_stale("us", "ST99.BIN") and not build_arc.is_stale("us", "ST99B.BIN")
    assert build_arc.ensure_unpacked("us", names) == ["ST99.BIN"]
    assert cached.read_bytes() == DATA
    cached.write_bytes(DATA[:-1])                               # wrong length
    assert build_arc.ensure_unpacked("us", names) == ["ST99.BIN"]
    assert cached.read_bytes() == DATA and build_arc.ensure_unpacked("us", names) == []
    build_arc.manifest_path("us", "PLAIN.BIN").write_text("- not a manifest")   # unusable manifest
    assert build_arc.ensure_unpacked("us", names) == ["PLAIN.BIN"]


def test_data_inputs_come_from_the_manifest_so_a_missing_file_still_appears(tree):
    build_arc.unpack_one("us", "ST99.BIN")
    (build_arc.arc_dir("us", "ST99.BIN") / "chunk_0000.bin").unlink()
    assert build_arc.data_inputs("us", "ST99.BIN") == [
        "extract/us/arc/ST99.BIN/manifest.yaml", "extract/us/arc/ST99.BIN/chunk_0000.bin"]


def test_data_inputs_name_the_manifest_first_and_every_data_file(tree):
    build_arc.unpack_one("us", "ST99B.BIN")
    assert build_arc.data_inputs("us", "ST99B.BIN") == [
        "extract/us/arc/ST99B.BIN/manifest.yaml", "extract/us/arc/ST99B.BIN/chunk_0001.bin"]


def test_cli_pack_writes_the_archive_and_reports_errors(tree, tmp_path):
    build_arc.unpack_one("us", "ST99.BIN")
    payload = tmp_path / "st99.bin"
    payload.write_bytes(CODE)
    out = tmp_path / "out" / "disc" / "ST99.BIN"
    assert build_arc.main(["pack", "ST99.BIN", "-o", str(out), "--payload", f"1={payload}"]) == 0
    assert out.read_bytes() == originals(tree)["ST99.BIN"] and not out.with_name("ST99.BIN.tmp").exists()
    payload.write_bytes(CODE[:HDR])
    with pytest.raises(SystemExit, match=r"ST99\.BIN chunk 1"):
        build_arc.main(["pack", "ST99.BIN", "-o", str(out), "--payload", f"1={payload}"])
    with pytest.raises(SystemExit, match="CHUNK=FILE"):
        build_arc.main(["pack", "ST99.BIN", "-o", str(out), "--payload", "nonsense"])


# --- the real inventory and archive set (skipped without `make extract`) -------------------------------

REAL = ROOT / "extract" / "us" / "disc" / "CDDATA" / "DAT"
needs_disc = pytest.mark.skipif(not REAL.is_dir(), reason="run `make extract`")


def check_lines():
    lines = [l.split() for l in (ROOT / "config" / "check.us.sha1").read_text().splitlines() if l.strip()]
    return {path: sha for sha, path in lines}


def test_the_real_code_chunks_are_the_51_archives_of_the_44_payloads():
    chunks = build_arc.code_chunks("us")
    assert len(chunks) == 51 and sum(len(s) for s in chunks.values()) == 51
    assert len({u["id"] for s in chunks.values() for u in s.values()}) == 44
    assert all(build_arc.out_path("us", a).startswith("build/us/disc/CDDATA/DAT/") for a in chunks)


def test_check_file_lists_the_205_archives():
    expected = check_lines()
    archives = {p: s for p, s in expected.items() if p.startswith("build/us/disc/CDDATA/DAT/")}
    assert len(archives) == 205 and len(expected) == 2 + 44 + 205
    for archive in build_arc.code_chunks("us"):
        assert build_arc.out_path("us", archive) in archives, archive


@needs_disc
def test_check_file_archive_hashes_are_those_of_the_extracted_files():
    expected = check_lines()
    names = build_arc.all_archives("us")
    assert len(names) == 205
    for name in names:
        want = expected[build_arc.out_path("us", name)]
        assert hashlib.sha1((REAL / name).read_bytes()).hexdigest() == want, name
