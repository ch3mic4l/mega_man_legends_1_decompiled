"""tools/extract_ovl.py on a synthetic archive (no game data), plus the inventory's shape."""
import hashlib
import os
import struct
import sys
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
import extract_ovl  # noqa: E402
import mmlarc  # noqa: E402

HDR = mmlarc.HEADER_SIZE


def chunk_header(ctype, size, sectors, param, path=b"..\\PROGBIN\\X.BIN"):
    buf = bytearray(HDR)
    struct.pack_into("<IIII", buf, 0, ctype, size, sectors, param)
    buf[mmlarc.PATH_OFFSET:mmlarc.PATH_OFFSET + len(path) + 1] = path + b"\0"
    return bytes(buf)


def archive(payload):
    """One type-0 code chunk (header + payload sectors) and the sentinel."""
    sectors = 1 + len(payload) // HDR
    return chunk_header(0, len(payload), sectors, 0x80100000) + payload + chunk_header(mmlarc.SENTINEL_TYPE, 0, 0, 0)


def unit(payload, name="ST99.BIN"):
    return {"id": "st99", "kind": "stage", "vram": "0x80100000", "size": len(payload),
            "sha1": hashlib.sha1(payload).hexdigest(), "archives": [{"archive": name, "chunk": 0}]}


@pytest.fixture
def arcdir(tmp_path, monkeypatch):
    d = tmp_path / "dat"
    d.mkdir()
    monkeypatch.setattr(mmlarc, "ARCHIVE_DIR", d)
    monkeypatch.setattr(extract_ovl, "ROOT", tmp_path)
    return d


def test_extract_payload_is_the_chunk_body(arcdir):
    payload = bytes(range(256)) * 8
    (arcdir / "ST99.BIN").write_bytes(archive(payload))
    assert extract_ovl.extract_payload(unit(payload)) == payload


def test_extract_payload_checks_size_and_sha1(arcdir):
    payload = bytes(range(256)) * 8
    (arcdir / "ST99.BIN").write_bytes(archive(payload))
    bad_size = unit(payload) | {"size": len(payload) + HDR}
    with pytest.raises(ValueError, match="inventory says"):
        extract_ovl.extract_payload(bad_size)
    bad_sha = unit(payload) | {"sha1": "0" * 40}
    with pytest.raises(ValueError, match="sha1"):
        extract_ovl.extract_payload(bad_sha)


def test_ensure_payloads_writes_once_and_rewrites_when_the_archive_is_newer(arcdir, tmp_path):
    payload = b"\x01\x02\x03\x04" * 512
    src = arcdir / "ST99.BIN"
    src.write_bytes(archive(payload))
    u = unit(payload)
    out = extract_ovl.payload_path("us", "st99")
    assert out == tmp_path / "extract" / "us" / "ovl" / "st99.bin"
    assert extract_ovl.ensure_payloads([u]) == ["st99"]
    assert out.read_bytes() == payload
    assert extract_ovl.ensure_payloads([u]) == []
    future = out.stat().st_mtime + 10
    os.utime(src, (future, future))
    assert extract_ovl.ensure_payloads([u]) == ["st99"]


def cached(arcdir, payload):
    """An up-to-date cache for `payload`: the archive is older than the extracted file."""
    src = arcdir / "ST99.BIN"
    src.write_bytes(archive(payload))
    u = unit(payload)
    assert extract_ovl.ensure_payloads([u]) == ["st99"]
    out = extract_ovl.payload_path("us", "st99")
    old = out.stat().st_mtime - 100
    os.utime(src, (old, old))  # from here on the mtime check alone would call the cache current
    assert extract_ovl.ensure_payloads([u]) == []
    return src, u, out


def test_cache_is_revalidated_when_inventory_metadata_changes(arcdir):
    payload = b"\x05\x06\x07\x08" * 512
    src, u, out = cached(arcdir, payload)
    # a changed inventory hash or size must reach extract_payload (which verifies it), whatever the mtimes
    with pytest.raises(ValueError, match="sha1"):
        extract_ovl.ensure_payloads([u | {"sha1": "1" * 40}])
    with pytest.raises(ValueError, match="inventory says"):
        extract_ovl.ensure_payloads([u | {"size": len(payload) + 4}])
    assert out.read_bytes() == payload  # a refused extraction leaves the cache alone


def test_cache_follows_a_changed_chunk_selection(arcdir):
    a, b = b"\x0a\x0b\x0c\x0d" * 512, b"\x0e\x0f\x10\x11" * 512
    src = arcdir / "ST99.BIN"
    src.write_bytes(archive(a)[:-HDR] + chunk_header(0, len(b), 1 + len(b) // HDR, 0x80100000) + b
                    + chunk_header(mmlarc.SENTINEL_TYPE, 0, 0, 0))
    ua = unit(a)
    assert extract_ovl.ensure_payloads([ua]) == ["st99"]
    old = extract_ovl.payload_path("us", "st99").stat().st_mtime - 100
    os.utime(src, (old, old))
    ub = unit(b) | {"archives": [{"archive": "ST99.BIN", "chunk": 1}]}
    assert extract_ovl.ensure_payloads([ub]) == ["st99"]
    assert extract_ovl.payload_path("us", "st99").read_bytes() == b


def test_a_damaged_cached_payload_is_rewritten(arcdir):
    payload = b"\x05\x06\x07\x08" * 512
    src, u, out = cached(arcdir, payload)
    out.write_bytes(payload[:-4] + b"\0\0\0\0")  # same size, other bytes
    assert extract_ovl.ensure_payloads([u]) == ["st99"]
    assert out.read_bytes() == payload
    out.write_bytes(payload[:-4])  # truncated
    assert extract_ovl.ensure_payloads([u]) == ["st99"]
    assert out.read_bytes() == payload


def test_ensure_payloads_reports_a_missing_archive(arcdir):
    with pytest.raises(SystemExit, match="make extract"):
        extract_ovl.ensure_payloads([unit(b"\0" * HDR)])


def test_inventory_lists_44_payloads_each_with_a_chunk():
    units = extract_ovl.load_units()
    assert len(units) == 44
    assert len({u["id"] for u in units}) == 44
    for u in units:
        assert u["archives"] and all(a["chunk"] >= 0 for a in u["archives"])
        assert u["size"] % 4 == 0 and len(u["sha1"]) == 40
