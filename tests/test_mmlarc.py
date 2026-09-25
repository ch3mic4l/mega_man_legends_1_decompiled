"""Tests for tools/mmlarc.py, built entirely on synthetic archives (no game data)."""
import copy
import struct
import sys
from pathlib import Path

import pytest

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))
import mmlarc  # noqa: E402

HDR = mmlarc.HEADER_SIZE


def make_header_bytes(ctype, size, sectors, param, path=b"", unknown_fields=None, tail_content=b""):
    """Build one raw 0x800-byte chunk header, matching real archives' layout. `tail_content` is
    placed right after the path's NUL, with the rest of the sector zero-padded."""
    if unknown_fields is None:
        unknown_fields = [0] * mmlarc.UNKNOWN_FIELD_COUNT
    buf = bytearray(HDR)
    struct.pack_into("<IIII", buf, 0, ctype, size, sectors, param)
    struct.pack_into(f"<{mmlarc.UNKNOWN_FIELD_COUNT}I", buf, mmlarc.UNKNOWN_FIELDS_OFFSET, *unknown_fields)
    field = path + b"\0" + tail_content
    assert mmlarc.PATH_OFFSET + len(field) <= HDR
    buf[mmlarc.PATH_OFFSET : mmlarc.PATH_OFFSET + len(field)] = field
    return bytes(buf)


def make_sentinel_bytes():
    return make_header_bytes(mmlarc.SENTINEL_TYPE, 0, 0, 0)


def make_type1_header_with_clut(*, colors=16, palettes=2, clut=None, path=b"..\\BG\\CHAR\\GAUGE01u.TIM",
                                 param=0x340, sectors=3, lead_junk=b"", trail_junk=b""):
    """Build a raw type-1 header with a real CLUT at the fixed offset 0x100 (colors/palettes read
    from header offsets 0x14/0x18), matching the type-1 handler in ROCK_NEO.EXE. `lead_junk`/
    `trail_junk` inject non-zero bytes outside the CLUT region, to exercise the fallback path."""
    if clut is None:
        n = colors * palettes * 2
        clut = bytes((i * 7 + 3) % 256 for i in range(n))
    assert len(clut) == colors * palettes * 2
    unknown_fields = [0xF8, colors, palettes, param, 0, 0x40, 0x100, 0, 0, 0, 0, 0]
    buf = bytearray(HDR)
    struct.pack_into("<IIII", buf, 0, 1, 0x8120, sectors, param)
    struct.pack_into(f"<{mmlarc.UNKNOWN_FIELD_COUNT}I", buf, mmlarc.UNKNOWN_FIELDS_OFFSET, *unknown_fields)
    field = path + b"\0"
    buf[mmlarc.PATH_OFFSET : mmlarc.PATH_OFFSET + len(field)] = field
    path_end = mmlarc.PATH_OFFSET + len(field)
    if lead_junk:
        assert path_end + len(lead_junk) <= mmlarc.TYPE1_CLUT_OFFSET
        buf[path_end : path_end + len(lead_junk)] = lead_junk
    clut_start = mmlarc.TYPE1_CLUT_OFFSET
    clut_end = clut_start + len(clut)
    assert clut_end <= HDR
    buf[clut_start:clut_end] = clut
    if trail_junk:
        assert clut_end + len(trail_junk) <= HDR
        buf[clut_end : clut_end + len(trail_junk)] = trail_junk
    return bytes(buf)


# --- header parse/build ---


def test_parse_header_fields_and_tail_split():
    data = make_header_bytes(0, 0x1234, 5, 0x80100000, path=b"..\\STAGE\\ST02\\ST02.PBD",
                              unknown_fields=list(range(12)))
    h = mmlarc.parse_header(data, 0)
    assert h.type == 0
    assert h.size == 0x1234
    assert h.sectors == 5
    assert h.param == 0x80100000
    assert h.unknown_fields == list(range(12))
    assert h.path == "..\\STAGE\\ST02\\ST02.PBD"
    assert h.tail_content == b""  # nothing but zero padding after the path here
    assert h.tail_padding == HDR - mmlarc.PATH_OFFSET - len(h.path) - 1


def test_parse_header_splits_nonzero_tail_from_trailing_padding():
    content = b"\x01\x02\x00\x03"  # a zero byte *inside* the content must survive
    data = make_header_bytes(9, 0x8120, 18, 0, path=b"..\\OBJ\\COMM\\KOUKA03.TIM", tail_content=content)
    h = mmlarc.parse_header(data, 0)
    assert h.tail_content == content
    assert h.tail_padding == HDR - mmlarc.PATH_OFFSET - len(h.path) - 1 - len(content)


def test_parse_header_rejects_missing_nul():
    data = bytearray(HDR)
    data[mmlarc.PATH_OFFSET:] = b"x" * (HDR - mmlarc.PATH_OFFSET)  # no NUL anywhere in the path region
    with pytest.raises(ValueError, match="NUL"):
        mmlarc.parse_header(bytes(data), 0)


def test_build_header_round_trips_parse():
    original = make_header_bytes(9, 0x8120, 18, 0x340, path=b"..\\OBJ\\COMM\\KOUKA03.TIM",
                                  unknown_fields=[0xf8, 0x10, 8, 0x340, 0, 0, 0, 0, 0, 0, 0, 0],
                                  tail_content=b"\x12\x34\x00\x56")
    h = mmlarc.parse_header(original, 0)
    rebuilt = mmlarc.build_header(h)
    assert rebuilt == original


def test_build_header_rejects_wrong_field_lengths():
    h = mmlarc.ChunkHeader(type=0, size=0, sectors=1, param=0, unknown_fields=[0] * 12, path="x",
                            tail_content=b"", tail_padding=5)  # 0x40 + 2 + 5 != 0x800
    with pytest.raises(ValueError, match="0x800"):
        mmlarc.build_header(h)


def test_build_header_rejects_wrong_unknown_field_count():
    h = mmlarc.ChunkHeader(type=0, size=0, sectors=1, param=0, unknown_fields=[0] * 5, path="",
                            tail_content=b"", tail_padding=HDR - mmlarc.PATH_OFFSET - 1)
    with pytest.raises(ValueError, match="unknown fields"):
        mmlarc.build_header(h)


# --- stride_sectors: one case per header variant discovered in exploration ---


def _header(ctype, sectors, param=0):
    return mmlarc.ChunkHeader(type=ctype, size=0, sectors=sectors, param=param, unknown_fields=[0] * 12,
                               path="", tail_content=b"", tail_padding=0)


def test_stride_normal_type_uses_declared_sectors():
    """Types 0, 2, 3, 5, 6, 7, 8: the declared sectors field IS the real on-disk stride."""
    assert mmlarc.stride_sectors(_header(0, sectors=5)) == 5
    assert mmlarc.stride_sectors(_header(5, sectors=12)) == 12


def test_stride_type1_with_real_param_is_declared_minus_one():
    """Type 1 with a real param value: the loader does one extra sector-counter decrement
    (func_8001C180) before entering the payload-copy state, so the true stride is one less than
    declared."""
    assert mmlarc.stride_sectors(_header(1, sectors=18, param=0x340)) == 17


def test_stride_type1_with_sentinel_param_uses_declared_sectors():
    """Type 1 with param == 0xFFFFFFFF takes the loader's other branch, which never reaches the
    extra decrement -- declared sectors is the real stride."""
    assert mmlarc.stride_sectors(_header(1, sectors=18, param=0xFFFFFFFF)) == 18


@pytest.mark.parametrize("ctype", [4, 9, 10])
def test_stride_types_4_9_10_always_one_sector(ctype):
    """Types 4, 9 and 10 (shared handler func_8001BF44 in ROCK_NEO.EXE) always advance exactly one
    sector regardless of the declared sectors/size fields -- confirmed against GAUGE.BIN, where a
    type-10 entry declares sectors=2 but the real next chunk is only one sector later."""
    assert mmlarc.stride_sectors(_header(ctype, sectors=18)) == 1
    assert mmlarc.stride_sectors(_header(ctype, sectors=1)) == 1


# --- archive-level walk, all on synthetic data ---


def _synthetic_archive(type1_tail=b"", type9_tail=b""):
    """A 3-chunk synthetic archive: one type-0 (code), one type-1 (real param, -1 stride, with a
    real payload plus optionally a non-zero header tail), one type-9 (always-one-sector, whose tail
    is its only data), then the sentinel -- one instance of each header variant."""
    chunk0_payload = b"\xAB" * (2 * HDR)  # type 0: 3 sectors declared, 2 sectors of payload
    chunk0 = make_header_bytes(0, len(chunk0_payload), 3, 0x800D8800, path=b"ARM00L.PBD") + chunk0_payload

    chunk1_payload = b"\xCD" * HDR  # type 1, param real: declared 3 -> real stride 2 -> 1 payload sector
    chunk1 = make_header_bytes(1, 0x100, 3, 0x340, path=b"..\\BG\\CHAR\\GAUGE01u.TIM",
                                tail_content=type1_tail) + chunk1_payload

    # type 9: declared sectors=18 is pure metadata, real stride is 1 (no bytes after the header)
    chunk2 = make_header_bytes(9, 0x8120, 18, 0, path=b"..\\OBJ\\COMM\\KOUKA03.TIM", tail_content=type9_tail)

    return chunk0 + chunk1 + chunk2 + make_sentinel_bytes()


def test_walk_archive_chunk_boundaries_and_payloads():
    data = _synthetic_archive()
    chunks = mmlarc.walk_archive(data)
    assert [c.header.type for c in chunks] == [0, 1, 9, mmlarc.SENTINEL_TYPE]
    assert chunks[0].offset == 0
    assert len(chunks[0].payload) == 2 * HDR
    assert chunks[1].offset == 3 * HDR
    assert len(chunks[1].payload) == HDR  # stride 2 sectors - 1 header sector
    assert chunks[2].offset == 3 * HDR + 2 * HDR
    assert chunks[2].payload == b""  # always-one-sector type: header only, no payload after it
    assert chunks[3].header.type == mmlarc.SENTINEL_TYPE
    assert chunks[3].offset + HDR == len(data)


def test_walk_archive_rejects_truncated_header():
    with pytest.raises(ValueError, match="truncated"):
        mmlarc.walk_archive(make_header_bytes(0, 0, 2, 0)[:HDR // 2])


def test_walk_archive_rejects_overrun():
    # declares 5 sectors but the file only has 2 -- the chunk can't fit
    data = make_header_bytes(0, 0, 5, 0)
    with pytest.raises(ValueError, match="overrun"):
        mmlarc.walk_archive(data)


def test_walk_archive_rejects_trailing_bytes_after_sentinel():
    data = make_sentinel_bytes() + b"\0" * HDR  # extra unexplained sector after the terminator
    with pytest.raises(ValueError, match="unexplained bytes"):
        mmlarc.walk_archive(data)


# --- manifest building: residue vs. inline data (reviewer round 2) ---


def test_build_manifest_type1_nonzero_tail_is_named_residue_not_hidden():
    """Type 1 (a multi-sector type with a real payload after the header) keeps a non-zero tail as
    a distinct, named, counted residue field -- it must not be silently merged into the payload."""
    tail = b"\x11\x22\x33"
    data = _synthetic_archive(type1_tail=tail)
    manifest, data_files = mmlarc.build_manifest(data)
    entry = manifest["chunks"][1]
    assert entry["type"] == 1
    assert entry["residue_size"] == len(tail)
    assert base64_decode(entry["residue_b64"]) == tail
    assert entry["inline_data_file"] is None
    # the real payload is untouched by the residue split
    assert entry["payload_size"] == HDR


def test_build_manifest_type9_nonzero_tail_becomes_inline_data_not_residue():
    """Type 9 (an always-one-sector type) has no bytes after its header at all -- its non-zero tail
    IS the chunk's data (e.g. an embedded palette) and must be written out as a payload file, not
    buried in the manifest as residue."""
    tail = b"\xAA\xBB\x00\xCC" * 4
    data = _synthetic_archive(type9_tail=tail)
    manifest, data_files = mmlarc.build_manifest(data)
    entry = manifest["chunks"][2]
    assert entry["type"] == 9
    assert entry["residue_size"] == 0
    assert entry["residue_b64"] == ""
    assert entry["inline_data_file"] is not None
    assert entry["inline_data_size"] == len(tail)
    assert data_files[entry["inline_data_file"]] == tail
    assert entry["payload_file"] is None  # never a bytes-after-header payload for this type


def test_build_manifest_zero_tail_has_no_residue_or_inline_data():
    data = _synthetic_archive()  # both tails empty
    manifest, _ = mmlarc.build_manifest(data)
    for entry in manifest["chunks"][:3]:
        assert entry["residue_size"] == 0
        assert entry["inline_data_file"] is None


def base64_decode(b64):
    import base64 as b64mod
    return b64mod.b64decode(b64)


# --- type-1 CLUT modeling (reviewer round 3: the "residue" on type 1 is a palette, not noise) ---


def _clut_archive(*, colors=16, palettes=2, clut=None, lead_junk=b"", trail_junk=b"", payload=None):
    """A 2-chunk archive: one type-1 chunk with a real CLUT (or, via lead_junk/trail_junk, one that
    doesn't fit the CLUT model) plus a payload, then the sentinel."""
    if payload is None:
        payload = b"\xCD" * HDR
    header = make_type1_header_with_clut(colors=colors, palettes=palettes, clut=clut, sectors=3,
                                          lead_junk=lead_junk, trail_junk=trail_junk)
    return header + payload + make_sentinel_bytes()


def test_type1_clut_extracted_at_fixed_offset():
    """_type1_clut must read exactly colors*palettes*2 bytes starting at header offset 0x100."""
    clut = bytes(range(32))  # colors=8, palettes=2 -> 32 bytes
    data = make_type1_header_with_clut(colors=8, palettes=2, clut=clut) + b"\xCD" * HDR + make_sentinel_bytes()
    chunks = mmlarc.walk_archive(data)
    assert mmlarc._type1_clut(data, chunks[0]) == clut


def test_type1_clut_returns_none_on_nonzero_lead():
    """Non-zero bytes between the path and offset 0x100 mean the CLUT model doesn't apply here."""
    data = _clut_archive(lead_junk=b"\x01")
    chunks = mmlarc.walk_archive(data)
    assert mmlarc._type1_clut(data, chunks[0]) is None


def test_type1_clut_returns_none_on_nonzero_trail():
    """Non-zero bytes after the CLUT (but still inside the header) mean the CLUT model doesn't
    apply here -- this is what the 8 real archives with data past the CLUT would need explaining
    some other way, not silently folded into the CLUT."""
    data = _clut_archive(trail_junk=b"\x01")
    chunks = mmlarc.walk_archive(data)
    assert mmlarc._type1_clut(data, chunks[0]) is None


def test_build_manifest_type1_clut_is_modeled_not_residue():
    clut = bytes((i * 7 + 3) % 256 for i in range(64))  # colors=16, palettes=2
    data = _clut_archive(colors=16, palettes=2, clut=clut)
    manifest, data_files = mmlarc.build_manifest(data)
    entry = manifest["chunks"][0]
    assert entry["type"] == 1
    assert entry["clut_modeled"] is True
    assert entry["clut_size"] == len(clut)
    assert data_files[entry["clut_file"]] == clut
    assert entry["residue_size"] == 0
    assert entry["residue_b64"] == ""
    assert entry["tail_padding"] == HDR - mmlarc.TYPE1_CLUT_OFFSET - len(clut)
    # the real pixel payload is untouched by the CLUT split
    assert entry["payload_size"] == HDR


def test_build_manifest_type1_falls_back_to_residue_when_clut_model_does_not_fit():
    """A type-1 chunk that doesn't match the fixed-offset CLUT shape (here: junk before the CLUT
    region) must not be silently mis-modeled -- it keeps the old, honest, named-residue behavior."""
    data = _clut_archive(lead_junk=b"\x99")
    manifest, data_files = mmlarc.build_manifest(data)
    entry = manifest["chunks"][0]
    assert entry["clut_modeled"] is False
    assert entry["clut_file"] is None
    assert entry["clut_size"] == 0
    assert entry["residue_size"] > 0


def test_pack_manifest_round_trips_type1_clut():
    data = _clut_archive(colors=256, palettes=1)
    manifest, data_files = mmlarc.build_manifest(data)
    assert mmlarc.pack_manifest(manifest, data_files) == data


def test_unpack_pack_round_trip_type1_clut(tmp_path):
    data = _clut_archive(colors=16, palettes=9)
    outdir = tmp_path / "unpacked"
    mmlarc.unpack_archive(data, outdir)
    assert mmlarc.pack_archive(outdir) == data


# --- unpack/pack round trip, disk-based CLI layer ---


def test_unpack_pack_round_trip(tmp_path):
    data = _synthetic_archive(type1_tail=b"\x01\x02\x03", type9_tail=b"\xAA\xBB\xCC\xDD")
    outdir = tmp_path / "unpacked"
    manifest = mmlarc.unpack_archive(data, outdir)
    assert manifest["chunk_count"] == 4

    rebuilt = mmlarc.pack_archive(outdir)
    assert rebuilt == data


def test_pack_manifest_in_memory_round_trip():
    data = _synthetic_archive(type1_tail=b"\x01\x02\x03", type9_tail=b"\xAA\xBB\xCC\xDD")
    manifest, data_files = mmlarc.build_manifest(data)
    assert mmlarc.pack_manifest(manifest, data_files) == data


# --- validate_manifest / pack_manifest: malformed manifests must be rejected, not silently packed ---


def _valid_manifest_and_files():
    data = _synthetic_archive(type1_tail=b"\x01\x02\x03", type9_tail=b"\xAA\xBB\xCC\xDD")
    return mmlarc.build_manifest(data)


def test_validate_rejects_out_of_order_index():
    manifest, files = _valid_manifest_and_files()
    manifest["chunks"][1]["index"] = 99
    with pytest.raises(ValueError, match="out of order"):
        mmlarc.pack_manifest(manifest, files)


def test_validate_rejects_offset_mismatch():
    manifest, files = _valid_manifest_and_files()
    manifest["chunks"][2]["offset"] += HDR
    with pytest.raises(ValueError, match="offset"):
        mmlarc.pack_manifest(manifest, files)


def test_validate_rejects_sentinel_not_last():
    manifest, files = _valid_manifest_and_files()
    # duplicate the sentinel into the middle of the chain -- walk_archive would stop there and
    # never see the rest, so pack must refuse to write it at all
    manifest["chunks"].insert(1, copy.deepcopy(manifest["chunks"][-1]))
    manifest["chunks"][1]["index"] = 1
    manifest["chunks"][1]["offset"] = manifest["chunks"][0]["offset"] + HDR * 3
    for i, entry in enumerate(manifest["chunks"][2:], start=2):
        entry["index"] = i
    manifest["chunk_count"] += 1
    with pytest.raises(ValueError, match="not the last entry"):
        mmlarc.pack_manifest(manifest, files)


def test_validate_rejects_missing_sentinel():
    manifest, files = _valid_manifest_and_files()
    manifest["chunks"].pop()  # drop the sentinel entry
    manifest["chunk_count"] -= 1
    with pytest.raises(ValueError, match="sentinel"):
        mmlarc.pack_manifest(manifest, files)


def test_validate_rejects_payload_size_inconsistent_with_stride():
    manifest, files = _valid_manifest_and_files()
    manifest["chunks"][0]["payload_size"] += HDR  # claims one more sector than the stride implies
    with pytest.raises(ValueError, match="payload_size"):
        mmlarc.pack_manifest(manifest, files)


def test_validate_rejects_missing_payload_file():
    manifest, files = _valid_manifest_and_files()
    name = manifest["chunks"][0]["payload_file"]
    del files[name]
    with pytest.raises(ValueError, match="missing"):
        mmlarc.pack_manifest(manifest, files)


def test_validate_rejects_payload_file_size_mismatch():
    manifest, files = _valid_manifest_and_files()
    name = manifest["chunks"][0]["payload_file"]
    files[name] = files[name] + b"\0"
    with pytest.raises(ValueError, match="bytes, manifest says"):
        mmlarc.pack_manifest(manifest, files)


def test_validate_rejects_always_one_sector_type_with_payload_file():
    manifest, files = _valid_manifest_and_files()
    entry = manifest["chunks"][2]  # the type-9 chunk
    entry["payload_file"] = "bogus.bin"
    entry["payload_size"] = 4
    files["bogus.bin"] = b"\0\0\0\0"
    with pytest.raises(ValueError, match="must not have a payload_file"):
        mmlarc.pack_manifest(manifest, files)


def test_validate_rejects_inline_data_on_non_one_sector_type():
    manifest, files = _valid_manifest_and_files()
    entry = manifest["chunks"][0]  # the type-0 chunk
    entry["inline_data_file"] = "bogus.bin"
    entry["inline_data_size"] = 4
    files["bogus.bin"] = b"\0\0\0\0"
    with pytest.raises(ValueError, match="inline_data_file is only valid"):
        mmlarc.pack_manifest(manifest, files)


def test_validate_rejects_archive_size_mismatch():
    manifest, files = _valid_manifest_and_files()
    manifest["archive_size"] += 1
    with pytest.raises(ValueError, match="archive_size"):
        mmlarc.pack_manifest(manifest, files)


def test_validate_rejects_chunk_count_mismatch():
    manifest, files = _valid_manifest_and_files()
    manifest["chunk_count"] += 1
    with pytest.raises(ValueError, match="chunk_count"):
        mmlarc.pack_manifest(manifest, files)


def _clut_manifest_and_files():
    return mmlarc.build_manifest(_clut_archive(colors=16, palettes=2))


def test_validate_rejects_clut_on_wrong_type():
    manifest, files = _valid_manifest_and_files()
    entry = manifest["chunks"][0]  # the type-0 chunk
    entry["clut_modeled"] = True
    entry["clut_file"] = "bogus.bin"
    entry["clut_size"] = 4
    files["bogus.bin"] = b"\0\0\0\0"
    with pytest.raises(ValueError, match="only valid for type 1"):
        mmlarc.pack_manifest(manifest, files)


def test_validate_rejects_clut_size_inconsistent_with_colors_palettes():
    manifest, files = _clut_manifest_and_files()
    manifest["chunks"][0]["clut_size"] += 2
    with pytest.raises(ValueError, match="colors\\*palettes\\*2"):
        mmlarc.pack_manifest(manifest, files)


def test_validate_rejects_missing_clut_file():
    manifest, files = _clut_manifest_and_files()
    name = manifest["chunks"][0]["clut_file"]
    del files[name]
    with pytest.raises(ValueError, match="missing"):
        mmlarc.pack_manifest(manifest, files)


def test_validate_rejects_clut_tail_padding_mismatch():
    manifest, files = _clut_manifest_and_files()
    manifest["chunks"][0]["tail_padding"] += 1
    with pytest.raises(ValueError, match="CLUT-implied"):
        mmlarc.pack_manifest(manifest, files)


def test_validate_rejects_clut_modeled_with_residue_also_set():
    manifest, files = _clut_manifest_and_files()
    manifest["chunks"][0]["residue_b64"] = "AAA="
    with pytest.raises(ValueError, match="must not also carry residue_b64"):
        mmlarc.pack_manifest(manifest, files)


def test_validate_rejects_sentinel_with_clut():
    manifest, files = _valid_manifest_and_files()
    manifest["chunks"][-1]["clut_modeled"] = True
    with pytest.raises(ValueError, match="must not have a CLUT"):
        mmlarc.pack_manifest(manifest, files)


# --- verify_one: in-memory, no temp files, OSError handled per archive ---


def test_mmlarc_never_uses_tempfile():
    """verify_one must round-trip entirely in memory -- no temp directories at all."""
    assert not hasattr(mmlarc, "tempfile")


def test_verify_one_reports_ok(tmp_path):
    archive = tmp_path / "SYNTH.BIN"
    archive.write_bytes(_synthetic_archive(type1_tail=b"\x01\x02", type9_tail=b"\xAA\xBB"))
    ok, message = mmlarc.verify_one(archive)
    assert ok
    assert message == "ok"


def test_verify_one_reports_mismatch_with_chunk_location(tmp_path, monkeypatch):
    """If pack_manifest ever produced different bytes than the original, verify_one must report
    which chunk the first difference falls in, not just that it failed."""
    data = _synthetic_archive()
    archive = tmp_path / "SYNTH.BIN"
    archive.write_bytes(data)

    real_pack = mmlarc.pack_manifest

    def corrupting_pack(manifest, data_files):
        rebuilt = bytearray(real_pack(manifest, data_files))
        rebuilt[3 * HDR] ^= 0xFF  # corrupt the first byte of chunk 1 (the type-1 chunk)
        return bytes(rebuilt)

    monkeypatch.setattr(mmlarc, "pack_manifest", corrupting_pack)
    ok, message = mmlarc.verify_one(archive)
    assert not ok
    assert "chunk 1" in message


def test_verify_one_missing_archive_does_not_raise(tmp_path):
    """A missing (or otherwise unreadable) archive must come back as a reported failure, not an
    uncaught OSError that would abort `verify --all` partway through 205 archives."""
    missing = tmp_path / "DOES_NOT_EXIST.BIN"
    ok, message = mmlarc.verify_one(missing)
    assert not ok
    assert "error reading archive" in message


def test_verify_one_unreadable_archive_does_not_raise(tmp_path):
    """A directory (or any other unreadable path) hits the same OSError path as a missing file."""
    a_directory = tmp_path / "IS_A_DIR.BIN"
    a_directory.mkdir()
    ok, message = mmlarc.verify_one(a_directory)
    assert not ok
    assert "error reading archive" in message


def test_verify_all_continues_past_a_failing_archive(tmp_path, monkeypatch, capsys):
    """cmd_verify --all must keep going and summarize after one archive fails, not abort."""
    archdir = tmp_path / "archives"
    archdir.mkdir()
    (archdir / "GOOD.BIN").write_bytes(_synthetic_archive())
    (archdir / "BAD.BIN").mkdir()  # a directory named *.BIN: read_bytes() raises OSError on it

    monkeypatch.setattr(mmlarc, "ARCHIVE_DIR", archdir)

    class Args:
        all = True
        archive = None

    rc = mmlarc.cmd_verify(Args())
    out = capsys.readouterr().out
    assert "[PASS] GOOD.BIN" in out
    assert "[FAIL] BAD.BIN" in out
    assert "1/2" in out
    assert rc != 0
