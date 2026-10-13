"""tools/pc/datawalk.py on synthetic archives built here (no game bytes): the image load, every decoder's node counts, the
checksum definition, the census classes, the findings and the exit codes."""
import collections
import io
import random
import struct
import sys
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
sys.path.insert(0, str(ROOT / "tools" / "pc"))
import datawalk  # noqa: E402
import mmlarc  # noqa: E402

STG_BASE = 0x80194000
IDX_BASE = 0x8015C000
HED_BASE = 0x8013A000
MDT_BASE = 0x80164000
EBD_BASE = 0x8016C000
PBD_BASE = 0x800E0000


def words(*ws):
    return b"".join(struct.pack("<I", w) for w in ws)


def chunk_bytes(ctype, base, path, payload, size=None):
    """One archive chunk: the 0x800 header, then the payload rounded up to whole sectors."""
    size = len(payload) if size is None else size
    payload = payload + b"\0" * (-len(payload) % 0x800)
    path_bytes = path.encode("latin-1") + b"\0"
    h = mmlarc.ChunkHeader(type=ctype, size=size, sectors=1 + len(payload) // 0x800, param=base,
                           unknown_fields=[0] * 12, path=path, tail_content=b"",
                           tail_padding=mmlarc.HEADER_SIZE - mmlarc.PATH_OFFSET - len(path_bytes))
    return mmlarc.build_header(h) + payload


def sentinel():
    h = mmlarc.ChunkHeader(type=0xFFFFFFFF, size=0, sectors=0, param=0, unknown_fields=[0] * 12, path="",
                           tail_content=b"", tail_padding=mmlarc.HEADER_SIZE - mmlarc.PATH_OFFSET - 1)
    return mmlarc.build_header(h)


NODE1_KEY = 0x800B0042   # an address-like key, which the HED record of node 1 carries too


def stg_payload():
    """Two nodes (0x60 bytes), one type-1 sublist at +0x60 (2 header words, one pair of packed pointers into the
    pair-target region [+0x70, +0x80)), then 0x20 bytes: the record array at +0x80 (node 1's pA), one record
    {colour word, colour word, pointer to +0x90, 0} and 16 more bytes."""
    node0 = [0xFFFFFFFF, 0, 0, 0, 0, 0] + [STG_BASE + 0x60] * 6
    node1 = [NODE1_KEY, STG_BASE + 0x80, 0, 0, 0, 0] + [STG_BASE + 0x60] + [0] * 5
    sub = [0x00000101, 0x7C00001D, 0x40000000 | (STG_BASE + 0x70 & 0xFFFFFF), 0x08000000 | (STG_BASE + 0x78 & 0xFFFFFF)]
    pairs = [0, 0, 0, 0]                                                # the pair-target region +0x70..+0x80
    data = [0x80008000, 0x800C800C, STG_BASE + 0x90, 0, 0, 0, 0, 0]
    return words(*node0, *node1, *sub, *pairs, *data)


def archive_bytes(extra=()):
    idx = struct.pack("<HHHHI", 0, 0, 0, 0, 0) + struct.pack("<HHHHI", 1, 2, 3, 4, STG_BASE + 0x30)
    hed = words(NODE1_KEY, STG_BASE + 0x30, 0, 0)
    mdt = words(2, 0x11111111, MDT_BASE + 20, 0x22222222, MDT_BASE + 22, 0x80008000, 0x800C800C)
    ebd = words(1, 0xE0, EBD_BASE + 20, 0, 0, EBD_BASE + 28, 0, 0x80050000, 5)
    pbd = words(PBD_BASE + 8, 0, 1, 2)
    parts = [
        chunk_bytes(0, IDX_BASE, "..\\MAP\\DATA\\X_MAP.IDX", idx),
        chunk_bytes(0, MDT_BASE, "..\\MAP\\DATA\\X_MAP.MDT", mdt),
        chunk_bytes(0, STG_BASE, "..\\SCR\\DATA\\X.STG", stg_payload()),
        chunk_bytes(0, HED_BASE, "..\\SCR\\DATA\\X.HED", hed),
        chunk_bytes(0, EBD_BASE, "..\\EMBIN\\X.EBD", ebd),
        chunk_bytes(0, PBD_BASE, "..\\PLBIN\\X.PBD", pbd),
        chunk_bytes(9, 0, "..\\OBJ\\X.TIM", b""),
        *extra,
        sentinel(),
    ]
    return b"".join(parts)


@pytest.fixture
def adir(tmp_path):
    (tmp_path / "X.BIN").write_bytes(archive_bytes())
    return tmp_path


def run_cli(capsys, *argv):
    code = datawalk.main(list(argv))
    return code, capsys.readouterr().out


def test_fnv1a32_vectors():
    assert datawalk.fnv1a32(b"") == 0x811C9DC5
    assert datawalk.fnv1a32(b"a") == 0xE40C292C
    assert datawalk.fnv1a32(b"foobar") == 0xBF9CF968


def test_checksum_is_sorted_distinct_ram_offsets_as_le_u32():
    expect = datawalk.fnv1a32(struct.pack("<2I", 0x4, 0x10))
    assert datawalk.checksum([0x80000010, 0x80000004, 0x80000004]) == expect
    assert datawalk.checksum([0x80100010, 0x80000004]) == datawalk.fnv1a32(struct.pack("<2I", 0x4, 0x100010))
    assert datawalk.checksum([]) == datawalk.FNV_BASIS


def test_kind_of():
    assert datawalk.kind_of("..\\MAP\\DATA\\ST05_MAP.IDX") == "IDX"
    assert datawalk.kind_of("..\\progbin\\r3_sup.bin") == "BIN"
    assert datawalk.kind_of("..\\OBJ\\X.TIM") == "TIM"
    assert datawalk.kind_of("noext") == "NONE"


def test_load_archive_only_type0_and_image(adir):
    arch = datawalk.load_archive(adir / "X.BIN")
    assert [c.kind for c in arch.chunks] == ["IDX", "MDT", "STG", "HED", "EBD", "PBD"]
    assert arch.image.u32(STG_BASE) == 0xFFFFFFFF
    assert arch.image.u32(HED_BASE + 4) == STG_BASE + 0x30
    assert arch.image.overlaps == []


def test_image_loads_true_size_only(tmp_path):
    # a small chunk whose sector-rounded payload would cover the next chunk's start must not overwrite it
    small = chunk_bytes(0, 0x80139F00, "..\\SCR\\DATA\\X.HD2", words(0x10, STG_BASE + 0x30, 0, 0))
    big = chunk_bytes(0, 0x8013A000, "..\\SCR\\DATA\\X.HED", words(0x20, STG_BASE + 0x30, 0, 0))
    (tmp_path / "Y.BIN").write_bytes(small + big + sentinel())
    arch = datawalk.load_archive(tmp_path / "Y.BIN")
    assert arch.image.u32(0x8013A000) == 0x20
    assert arch.image.overlaps == []


def test_image_reports_overlap(tmp_path):
    a = chunk_bytes(0, 0x80100000, "..\\A.PBD", words(1, 2, 3, 4))
    b = chunk_bytes(0, 0x80100008, "..\\B.PBD", words(5, 6))
    (tmp_path / "Z.BIN").write_bytes(a + b + sentinel())
    assert datawalk.load_archive(tmp_path / "Z.BIN").image.overlaps == [(0, 1)]


def test_chunk_outside_ram_is_an_error(tmp_path):
    (tmp_path / "W.BIN").write_bytes(chunk_bytes(0, 0x801FFFF0, "..\\A.PBD", words(0) * 8, size=32) + sentinel())
    with pytest.raises(ValueError):
        datawalk.load_archive(tmp_path / "W.BIN")


def walk_nodes(arch, name):
    (chunk, dec), = datawalk.walk(arch, name)
    return {t: sorted(a) for t, a in dec.nodes.items()}, dec


def test_idx_walk(adir):
    arch = datawalk.load_archive(adir / "X.BIN")
    nodes, dec = walk_nodes(arch, "idx")
    assert nodes == {"idx-rec": [IDX_BASE + 12], "stg-node": [STG_BASE + 0x30], "stg-sublist": [STG_BASE + 0x60]}
    assert dec.fields == {IDX_BASE + 12 + 8: "inter"}
    assert dec.findings == []


def test_hed_walk(adir):
    arch = datawalk.load_archive(adir / "X.BIN")
    nodes, dec = walk_nodes(arch, "hed")
    assert nodes == {"hed-rec": [HED_BASE], "stg-node": [STG_BASE + 0x30]}
    assert dec.fields == {HED_BASE + 4: "inter"} and dec.key_fields == {HED_BASE}
    assert dec.witnessed == {STG_BASE + 0x30}
    assert dec.findings == []


def test_stg_walk(adir):
    arch = datawalk.load_archive(adir / "X.BIN")
    nodes, dec = walk_nodes(arch, "stg")
    assert nodes == {"stg-node": [STG_BASE, STG_BASE + 0x30], "stg-sublist": [STG_BASE + 0x60],
                     "stg-recarr": [STG_BASE + 0x80]}
    assert dec.findings == []
    assert dec.record_floor == STG_BASE + 0x70
    assert dec.packed == {STG_BASE + 0x68, STG_BASE + 0x6C}
    assert dec.record_words == {STG_BASE + 0x88}
    assert STG_BASE + 0x34 in dec.fields and not dec.cand_fields


def test_mdt_walk_allows_unaligned_runs(adir):
    arch = datawalk.load_archive(adir / "X.BIN")
    nodes, dec = walk_nodes(arch, "mdt")
    assert nodes == {"mdt-hdr": [MDT_BASE], "mdt-run": [MDT_BASE + 20, MDT_BASE + 22]}
    assert dec.fields == {MDT_BASE + 8: "intra"}            # the first run is exactly the end of the header: confirmed
    assert dec.cand_fields == {MDT_BASE + 16}               # the other run only passes the range test: candidate
    assert dec.findings == []


def test_ebd_walk_closure(adir):
    arch = datawalk.load_archive(adir / "X.BIN")
    nodes, dec = walk_nodes(arch, "ebd")
    assert nodes == {"ebd-rec": [EBD_BASE + 4], "ebd-ptrtab": [EBD_BASE + 20], "ebd-leaf": [EBD_BASE + 28]}
    assert dec.fields == {EBD_BASE + 8: "intra"}
    assert dec.closure_words == {EBD_BASE + 20: "ptrtab"}   # reached, not confirmed: a candidate
    assert dec.findings == []


def test_pbd_walk_header_and_closure(adir):
    arch = datawalk.load_archive(adir / "X.BIN")
    nodes, dec = walk_nodes(arch, "pbd")
    assert nodes == {"pbd-hdr": [PBD_BASE], "pbd-leaf": [PBD_BASE + 8]}
    assert dec.cand_fields == {PBD_BASE}                    # the header's definition is circular: candidate
    assert dec.fields == {}


def test_interval_closure_shapes():
    base = 0x80100000
    w = [base + 4, 0, base + 12, 7, base + 4, 9]
    shapes, ptrs = datawalk.interval_closure(w, base, 24, [base + 4])
    # T = {+4, +12}; node +4 = words 1..2 = [0, base+12]: ptrtab; node +12 = words 3..5 = [7, base+4, 9]: mixed
    assert shapes == {base + 4: "ptrtab", base + 12: "mixed"}
    assert ptrs == {base + 8: "ptrtab", base + 16: "mixed"}
    # a lower bound keeps a target under it out of T
    shapes, ptrs = datawalk.interval_closure(w, base, 24, [base + 12], lo=base + 8)
    assert shapes == {base + 12: "leaf"} and ptrs == {}


def test_findings_pointer_off_grid(adir):
    data = bytearray((adir / "X.BIN").read_bytes())
    # IDX record 1 pointer off the 0x30 grid (the IDX chunk is the first one: its payload follows its header)
    struct.pack_into("<I", data, mmlarc.HEADER_SIZE + 12 + 8, STG_BASE + 0x31)
    (adir / "X.BIN").write_bytes(bytes(data))
    arch = datawalk.load_archive(adir / "X.BIN")
    (_, dec), = datawalk.walk(arch, "idx")
    assert any("not on the STG node grid" in f for f in dec.findings)


def test_findings_sublist_does_not_tile(adir):
    data = bytearray((adir / "X.BIN").read_bytes())
    stg_off = next(ch.offset + mmlarc.HEADER_SIZE for ch in mmlarc.walk_archive(bytes(data))
                   if ch.header.param == STG_BASE)
    # node 1 gets a second sublist at +0x78, inside the first one's span: the first no longer ends where it starts
    struct.pack_into("<I", data, stg_off + 0x30 + 4 * 7, STG_BASE + 0x68)
    struct.pack_into("<I", data, stg_off + 0x68, 0x00000001)
    (adir / "X.BIN").write_bytes(bytes(data))
    arch = datawalk.load_archive(adir / "X.BIN")
    (_, dec), = datawalk.walk(arch, "stg")
    assert any("the next one starts at" in f for f in dec.findings)


def test_census_classes(adir):
    arch = datawalk.load_archive(adir / "X.BIN")

    out = io.StringIO()
    findings, inst, uniq = datawalk.census([arch], out)
    assert findings == []
    assert inst["IDX"]["conf-inter"] == 1
    assert inst["HED"]["conf-inter"] == 1 and inst["HED"]["np-key"] == 1      # the pointer and the key that matches
    assert inst["MDT"]["conf-intra"] == 1 and inst["MDT"]["cand-typed"] == 1
    assert inst["MDT"]["unres-low"] == 1 and inst["MDT"]["unres-main"] == 1   # colour words 0x80008000, 0x800C800C
    assert inst["EBD"] == {"conf-intra": 1, "cand-closure-table": 1, "unres-main": 1}
    assert inst["PBD"]["cand-typed"] == 1 and inst["PBD"]["conf-intra"] == 0
    # STG: 6 + 1 sublist pointers and pA confirmed; the packed pair words are not address-like (counted apart); the one
    # record word is a candidate; the colour words are unresolved; node 1's key is a witnessed key
    assert inst["STG"]["conf-intra"] == 8 and inst["STG"]["cand-record"] == 1 and inst["STG"]["np-key"] == 1
    assert inst["STG"]["packed-confirmed"] == 2
    assert inst["STG"]["unres-low"] == 1 and inst["STG"]["unres-main"] == 1
    assert uniq == inst                                  # one instance of every payload
    text = out.getvalue()
    assert "census: 6 type-0 chunks (6 unique payloads)" in text
    assert "-- by evidence level (per instance)" in text and "unresolved" in text


def test_census_counts_unique_payloads_once(tmp_path):
    a = chunk_bytes(0, 0x80100000, "..\\A.MSG", words(0x80010000, 1))
    (tmp_path / "A.BIN").write_bytes(a + sentinel())
    (tmp_path / "B.BIN").write_bytes(a + sentinel())
    archives = [datawalk.load_archive(tmp_path / "A.BIN"), datawalk.load_archive(tmp_path / "B.BIN")]

    _, inst, uniq = datawalk.census(archives, io.StringIO())
    assert inst["MSG"]["unres-main"] == 2 and uniq["MSG"]["unres-main"] == 1


def test_cli_walk_lines_and_summary(adir, capsys):
    code, out = run_cli(capsys, "--archive-dir", str(adir), "X.BIN", "--walks", "idx,ebd")
    lines = out.splitlines()
    assert code == 0
    assert lines[0].startswith("X.BIN IDX@8015C000 idx-rec=1 stg-node=1 stg-sublist=1 nodes=3 fnv1a32=0x")
    assert lines[1].startswith("X.BIN EBD@8016C000 ebd-leaf=1 ebd-ptrtab=1 ebd-rec=1 nodes=3 fnv1a32=0x")
    assert lines[-1].startswith("datawalk: 1 archives, 2 walks, 6 nodes, 0 findings, all-fnv1a32=0x")
    expect = datawalk.checksum([IDX_BASE + 12, STG_BASE + 0x30, STG_BASE + 0x60])
    assert "fnv1a32=0x%08X" % expect in lines[0]


def test_cli_all_skips_archives_without_the_walked_kinds(adir, capsys):
    (adir / "M.BIN").write_bytes(chunk_bytes(0, 0x801E4000, "..\\MESS\\X.MSG", words(1, 2)) + sentinel())
    code, out = run_cli(capsys, "--archive-dir", str(adir), "--all")
    assert code == 0
    assert "1 archives" in out.splitlines()[-1]


def test_cli_finding_exits_1(adir, capsys):
    data = bytearray((adir / "X.BIN").read_bytes())
    for ch in mmlarc.walk_archive(bytes(data)):
        if ch.header.param == EBD_BASE:
            struct.pack_into("<I", data, ch.offset + mmlarc.HEADER_SIZE + 8, 0x80300000)    # slot 0 out of RAM chunk
    (adir / "X.BIN").write_bytes(bytes(data))
    code, out = run_cli(capsys, "--archive-dir", str(adir), "X.BIN", "--walks", "ebd")
    assert code == 1
    assert "finding: X.BIN EBD@8016C000: record 0 slot 0: pointer 0x80300000 is outside the body" in out


def test_cli_setup_errors_exit_2(tmp_path, capsys):
    assert datawalk.main(["--archive-dir", str(tmp_path), "--all"]) == 2
    assert datawalk.main(["--archive-dir", str(tmp_path), "NOPE.BIN"]) == 2
    (tmp_path / "X.BIN").write_bytes(archive_bytes())
    assert datawalk.main(["--archive-dir", str(tmp_path), "X.BIN", "--walks", "bogus"]) == 2


def test_hed_without_terminator_is_a_finding(tmp_path):
    stg = chunk_bytes(0, STG_BASE, "..\\X.STG", stg_payload())
    hed = chunk_bytes(0, HED_BASE, "..\\X.HED", words(NODE1_KEY, STG_BASE + 0x30))
    (tmp_path / "H.BIN").write_bytes(stg + hed + sentinel())
    arch = datawalk.load_archive(tmp_path / "H.BIN")
    (_, dec), = datawalk.walk(arch, "hed")
    assert dec.findings == ["H.BIN HED@8013A000: no {0,0} terminator"]


def test_overlap_is_a_finding(tmp_path, capsys):
    a = chunk_bytes(0, 0x80100000, "..\\A.PBD", words(1, 2, 3, 4))
    b = chunk_bytes(0, 0x80100008, "..\\B.PBD", words(5, 6))
    (tmp_path / "Z.BIN").write_bytes(a + b + sentinel())
    code, out = run_cli(capsys, "--archive-dir", str(tmp_path), "Z.BIN", "--walks", "pbd")
    assert code == 1
    assert "finding: Z.BIN: type-0 chunks 0 and 1 overlap in RAM" in out


# ---------------------------------------------------------------------------------------------- controls
def ebd_archive(tmp_path, body, name="E.BIN", header=None, n=1):
    """An archive with one EBD chunk: n=1 record {kind 128, p0 = the body start}, then `body` words."""
    body_start = EBD_BASE + 4 + 16 * n
    head = header if header is not None else [0x80, body_start, 0, 0]
    payload = words(n, *head, *body)
    (tmp_path / name).write_bytes(chunk_bytes(0, EBD_BASE, "..\\EMBIN\\X.EBD", payload) + sentinel())
    return datawalk.load_archive(tmp_path / name)


def test_ebd_planted_values_are_candidates_never_confirmed(tmp_path):
    # control for the r1 review: a valid header over a zero body accepted any planted in-chunk value as a pointer
    body_start = EBD_BASE + 20
    body = [0] * 40
    # a chain from the root node (body word 0 is in it): each planted word sits in the node the previous one names
    planted = {0: body_start + 8, 2: body_start + 16, 4: body_start + 60, 20: body_start + 100}
    for i, x in planted.items():
        body[i] = x
    arch = ebd_archive(tmp_path, body)
    (chunk, dec), = datawalk.walk(arch, "ebd")
    assert dec.findings == []
    assert list(dec.fields) == [EBD_BASE + 8]                  # only the header slot is confirmed
    assert len(dec.closure_words) == len(planted)              # reached planted words are candidates
    assert not set(dec.closure_words) & set(dec.fields)
    counts = datawalk.classify_chunk(arch, chunk, dec)
    assert counts["conf-intra"] == 1
    assert counts["cand-closure-table"] + counts["cand-closure-mixed"] + counts["unres-intra"] == len(planted)
    # a planted resident address, an out-of-RAM value and an unaligned in-chunk value are never pointers
    body = [0] * 40
    body[3], body[9], body[15] = 0x80050000, 0x80300000, body_start + 6
    arch = ebd_archive(tmp_path, body, "F.BIN")
    (chunk, dec), = datawalk.walk(arch, "ebd")
    counts = datawalk.classify_chunk(arch, chunk, dec)
    assert counts["unres-main"] == 1 and counts["unres-intra"] == 1 and counts["conf-intra"] == 1
    assert sum(v for k, v in counts.items() if k.startswith("cand")) == 0
    assert dec.findings == []


def test_ebd_header_slots_confirmed_only_with_their_own_test(tmp_path):
    # control for the r2 review: a valid kind-32 header, p0 at the end of the header and a zero body; 100 random aligned
    # body addresses planted in p1/p2 are never confirmed, and never a finding either
    rng = random.Random(7)
    body_start = EBD_BASE + 4 + 16
    n_body = 60
    for trial in range(100):
        p1 = body_start + 4 * rng.randrange(1, n_body)
        p2 = body_start + 4 * rng.randrange(1, n_body)
        arch = ebd_archive(tmp_path, [0] * n_body, "P%d.BIN" % trial, header=[0x20, body_start, p1, p2])
        (chunk, dec), = datawalk.walk(arch, "ebd")
        assert dec.findings == []
        assert dec.fields == {EBD_BASE + 8: "intra"}                      # p0 is exactly the end of the header
        assert dec.cand_fields == {EBD_BASE + 12, EBD_BASE + 16}
        counts = datawalk.classify_chunk(arch, chunk, dec)
        assert counts["conf-intra"] == 1 and counts["cand-typed"] == 2
    # a second record: its p0 is not the end of the header, so it is a candidate; a slot that is exactly the end of the
    # header (an independent exact-value test) is confirmed wherever it sits
    body_start2 = EBD_BASE + 4 + 32
    hdr = [0x20, body_start2 + 16, 0, 0, 0x20, body_start2 + 32, body_start2, 0]
    arch = ebd_archive(tmp_path, [0] * n_body, "Q.BIN", header=hdr, n=2)
    (_, dec), = datawalk.walk(arch, "ebd")
    assert dec.findings == []
    assert dec.fields == {EBD_BASE + 4 + 16 + 8: "intra"}                  # record 1, p1
    assert dec.cand_fields == {EBD_BASE + 8, EBD_BASE + 4 + 16 + 4}        # record 0 p0, record 1 p0


def test_ebd_header_tests_reject_and_demote(tmp_path):
    body_start = EBD_BASE + 20
    # top byte of the head word set
    arch = ebd_archive(tmp_path, [0] * 8, header=[0x01000080, body_start, 0, 0])
    (_, dec), = datawalk.walk(arch, "ebd")
    assert any("non-zero top byte" in f for f in dec.findings)
    assert dec.fields == {} and dec.cand_fields == {EBD_BASE + 8}      # demoted, not confirmed
    # kind 128 fills p0 only
    arch = ebd_archive(tmp_path, [0] * 8, "B.BIN", header=[0x80, body_start, body_start + 4, 0])
    (_, dec), = datawalk.walk(arch, "ebd")
    assert any("kind 128 has a pointer in slot 1" in f for f in dec.findings)
    # the lowest slot must be the end of the header
    arch = ebd_archive(tmp_path, [0] * 8, "C.BIN", header=[0x80, body_start + 8, 0, 0])
    (_, dec), = datawalk.walk(arch, "ebd")
    assert any("lowest slot" in f for f in dec.findings) and dec.fields == {}
    # p0 null
    arch = ebd_archive(tmp_path, [0] * 8, "D.BIN", header=[0x80, 0, 0, 0])
    (_, dec), = datawalk.walk(arch, "ebd")
    assert any("p0 is null" in f for f in dec.findings)


def patch_stg(adir, patches):
    """Rewrite words of the synthetic STG chunk: {byte offset in the chunk: value}."""
    data = bytearray((adir / "X.BIN").read_bytes())
    stg_off = next(ch.offset + mmlarc.HEADER_SIZE for ch in mmlarc.walk_archive(bytes(data))
                   if ch.header.param == STG_BASE)
    for off, value in patches.items():
        struct.pack_into("<I", data, stg_off + off, value)
    (adir / "X.BIN").write_bytes(bytes(data))
    return datawalk.load_archive(adir / "X.BIN")


def test_stg_pab_phase_and_region_tests(adir):
    # a second record array 4 bytes off the first one's 16-byte phase: a finding, and pA/pB are demoted to candidates
    arch = patch_stg(adir, {0x30 + 8: STG_BASE + 0x94})
    (_, dec), = datawalk.walk(arch, "stg")
    assert any("16-byte phase" in f for f in dec.findings)
    assert STG_BASE + 0x34 in dec.cand_fields and STG_BASE + 0x38 in dec.cand_fields
    assert STG_BASE + 0x34 not in dec.fields
    # a pointer into the sublist span (before the end of the sublists)
    arch = patch_stg(adir, {0x30 + 8: STG_BASE + 0x64})
    (_, dec), = datawalk.walk(arch, "stg")
    assert any("before the end of the sublists" in f for f in dec.findings)


def test_stg_packed_target_tests(adir):
    # target past the first record array
    arch = patch_stg(adir, {0x68: 0x40000000 | (STG_BASE + 0x90 & 0xFFFFFF)})
    (_, dec), = datawalk.walk(arch, "stg")
    assert any("outside the pair-target region" in f for f in dec.findings)
    assert STG_BASE + 0x68 not in dec.packed and STG_BASE + 0x6C in dec.packed
    # target off the 8-byte step
    arch = patch_stg(adir, {0x6C: 0x08000000 | (STG_BASE + 0x7C & 0xFFFFFF)})
    (_, dec), = datawalk.walk(arch, "stg")
    assert any("off its 8-byte step" in f for f in dec.findings)
    # target outside the chunk
    arch = patch_stg(adir, {0x6C: 0x08000000 | 0x300000})
    (_, dec), = datawalk.walk(arch, "stg")
    assert any("leaves the chunk" in f for f in dec.findings)


def test_stg_record_stride_is_a_test(adir):
    # the same pointer word one word earlier is off the 16-byte stride: not a candidate, so unresolved in the census
    arch = patch_stg(adir, {0x88: 0, 0x84: STG_BASE + 0x90})
    (chunk, dec), = datawalk.walk(arch, "stg")
    assert dec.record_words == set()
    counts = datawalk.classify_chunk(arch, chunk, dec)
    assert counts["cand-record"] == 0 and counts["unres-intra"] == 1
    # a target before the first record array
    arch = patch_stg(adir, {0x88: STG_BASE + 0x74})
    (chunk, dec), = datawalk.walk(arch, "stg")
    assert dec.record_words == set()


SUB_FIELDS = {STG_BASE + 0x18 + 4 * j for j in range(6)} | {STG_BASE + 0x30 + 0x18}   # the 7 sub[] words
PA = STG_BASE + 0x34


def test_stg_sublist_runs_past_the_chunk_withdraws_every_dependent_class(adir):
    # r2 review: a malformed sublist length (31 pairs run past the chunk) must not leave the sub[] words, pA, the packed
    # words or the record words confirmed, nor the failed target in the followed sets
    arch = patch_stg(adir, {0x60: 0x00001F01})
    (chunk, dec), = datawalk.walk(arch, "stg")
    assert any("runs past the chunk" in f for f in dec.findings)
    assert dec.fields == {}
    assert dec.cand_fields == SUB_FIELDS | {PA}
    assert dec.packed == set() and dec.record_words == set()
    assert dec.nodes["stg-sublist"] == set() and dec.proposed_sublists == {STG_BASE + 0x60}
    assert "stg-recarr" not in dec.nodes or not dec.nodes["stg-recarr"]
    counts = datawalk.classify_chunk(arch, chunk, dec)
    assert counts["conf-intra"] == 0 and counts["cand-typed"] == 8 and counts["cand-record"] == 0
    assert counts["packed-confirmed"] == 0
    # IDX does not follow the failed target and its pointer is a candidate
    (_, idec), = datawalk.walk(arch, "idx")
    assert any("is not a tiled sublist" in f for f in idec.findings)
    assert idec.nodes["stg-sublist"] == set()
    assert idec.fields == {} and idec.cand_fields == {IDX_BASE + 12 + 8}


def test_stg_broken_tiling_withdraws_the_dependent_classes(adir):
    # node 1 gets a second sublist at +0x68, inside the first one's span: the first no longer ends where the next starts
    arch = patch_stg(adir, {0x30 + 4 * 7: STG_BASE + 0x68, 0x68: 0x00000001})
    (chunk, dec), = datawalk.walk(arch, "stg")
    assert any("the next one starts at" in f for f in dec.findings)
    assert dec.fields == {} and dec.nodes["stg-sublist"] == set()
    assert dec.proposed_sublists == {STG_BASE + 0x60, STG_BASE + 0x68}
    assert dec.packed == set() and dec.packed_cand and dec.record_words == set()
    counts = datawalk.classify_chunk(arch, chunk, dec)
    assert counts["conf-intra"] == 0 and counts["packed-confirmed"] == 0
    (_, idec), = datawalk.walk(arch, "idx")
    assert idec.nodes["stg-sublist"] == set() and idec.fields == {}


def test_stg_partial_tiling_keeps_only_the_tiled_sublist(adir):
    # a second sublist right after the first, whose length runs past the chunk: the first one is tiled (its sub[] words
    # stay confirmed, IDX follows it), everything that needs the whole span is withdrawn
    arch = patch_stg(adir, {0x30 + 4 * 7: STG_BASE + 0x70, 0x70: 0x00001F01})
    (chunk, dec), = datawalk.walk(arch, "stg")
    assert any("sublist 0x%08X runs past the chunk" % (STG_BASE + 0x70) in f for f in dec.findings)
    confirmed = SUB_FIELDS - {STG_BASE + 0x30 + 0x1C}
    assert set(dec.fields) == confirmed and dec.cand_fields == {STG_BASE + 0x30 + 0x1C, PA}
    assert dec.nodes["stg-sublist"] == {STG_BASE + 0x60}
    assert dec.packed == set() and dec.packed_cand == {STG_BASE + 0x68, STG_BASE + 0x6C}
    assert dec.record_words == set()
    counts = datawalk.classify_chunk(arch, chunk, dec)
    assert counts["packed-confirmed"] == 0 and counts["packed-candidate"] == 2
    (_, idec), = datawalk.walk(arch, "idx")
    assert idec.nodes["stg-sublist"] == {STG_BASE + 0x60}
    assert any("0x%08X" % (STG_BASE + 0x70) in f and "is not a tiled sublist" in f for f in idec.findings)
    assert idec.fields == {} and idec.cand_fields == {IDX_BASE + 12 + 8}


def test_stg_packed_and_record_classes_stay_confirmed_when_the_checks_pass(adir):
    arch = datawalk.load_archive(adir / "X.BIN")
    (chunk, dec), = datawalk.walk(arch, "stg")
    assert dec.findings == []
    assert set(dec.fields) == SUB_FIELDS | {PA} and dec.cand_fields == set()
    assert dec.packed == {STG_BASE + 0x68, STG_BASE + 0x6C} and dec.packed_cand == set()
    assert dec.nodes["stg-sublist"] == dec.proposed_sublists == {STG_BASE + 0x60}
    # one packed target failing its own region test is a finding and a candidate; the other stays confirmed
    arch = patch_stg(adir, {0x68: 0x40000000 | (STG_BASE + 0x90 & 0xFFFFFF)})
    (chunk, dec), = datawalk.walk(arch, "stg")
    assert dec.packed == {STG_BASE + 0x6C} and dec.packed_cand == {STG_BASE + 0x68}
    assert set(dec.fields) == SUB_FIELDS | {PA}


def test_hed_key_mismatch_is_a_finding(tmp_path):
    stg = chunk_bytes(0, STG_BASE, "..\\X.STG", stg_payload())
    hed = chunk_bytes(0, HED_BASE, "..\\X.HED", words(0x1234, STG_BASE + 0x30, 0, 0))
    (tmp_path / "H.BIN").write_bytes(stg + hed + sentinel())
    arch = datawalk.load_archive(tmp_path / "H.BIN")
    (_, dec), = datawalk.walk(arch, "hed")
    assert any("differs from the key" in f for f in dec.findings)
    assert dec.fields == {} and dec.key_fields == set()


def test_mdt_run_before_the_header_end_is_a_finding(tmp_path):
    mdt = words(2, 0x11, MDT_BASE + 20, 0x22, MDT_BASE + 8, 0x80008000, 0)
    (tmp_path / "M.BIN").write_bytes(chunk_bytes(0, MDT_BASE, "..\\X.MDT", mdt) + sentinel())
    arch = datawalk.load_archive(tmp_path / "M.BIN")
    (_, dec), = datawalk.walk(arch, "mdt")
    assert any("entry 1: pointer" in f and "outside the cell data" in f for f in dec.findings)


def test_idx_propagates_stg_findings(adir, capsys):
    # P3: an invalid STG pointer reached from IDX makes the default (--all) walk exit 1
    patch_stg(adir, {0x30 + 4 * 6: 0x80300000})        # node 1's first sublist pointer leaves RAM
    code, out = run_cli(capsys, "--archive-dir", str(adir), "--all")
    assert code == 1
    assert "sublist pointer 0x80300000 is outside the sublist span" in out
    assert "finding: X.BIN IDX@8015C000: record 1: sublist 0x80300000 of node" in out


def test_idx_rejects_a_sublist_the_stg_decoder_did_not_tile(adir):
    # the node's sublist pointer is one the STG decoder refused: the IDX walk does not follow it into its checksum set
    arch = patch_stg(adir, {0x48: 0x80300000})
    (_, dec), = datawalk.walk(arch, "idx")
    assert any("is not a tiled sublist of the STG chunk" in f for f in dec.findings)
    assert 0x80300000 not in dec.nodes["stg-sublist"]
    assert dec.fields == {} and dec.cand_fields == {IDX_BASE + 12 + 8}      # the pointer is a candidate, not confirmed


def test_hed_propagates_stg_findings(adir):
    arch = patch_stg(adir, {0x30 + 4 * 6: 0x80300000})
    (_, dec), = datawalk.walk(arch, "hed")
    assert any("outside the sublist span" in f for f in dec.findings)


# ---------------------------------------------------------------------------------------------- callbacks
def make_elf(path, symbols=(), symtab=True):
    """A minimal 32-bit little-endian MIPS ELF with a symbol table: symbols = [(name, address, 'FUNC'|'OBJECT')]."""
    strtab = b"\0"
    entries = [struct.pack("<IIIBBH", 0, 0, 0, 0, 0, 0)]
    for name, addr, kind in symbols:
        entries.append(struct.pack("<IIIBBH", len(strtab), addr, 4, (1 << 4) | (2 if kind == "FUNC" else 1), 0, 1))
        strtab += name.encode() + b"\0"
    symdata = b"".join(entries)
    shstr = b"\0.strtab\0.symtab\0.shstrtab\0"
    names = {".strtab": 1, ".symtab": 9, ".shstrtab": 17}
    off = 52
    blobs = [(strtab, 3, 0, 0, 0, names[".strtab"]), (symdata, 2, 1, 1, 16, names[".symtab"]),
             (shstr, 3, 0, 0, 0, names[".shstrtab"])]
    if not symtab:
        blobs = [blobs[0], blobs[2]]
    body, sections = b"", [struct.pack("<10I", *([0] * 10))]
    for data, typ, link, info, ent, nm in blobs:
        if symtab or data is not symdata:
            sections.append(struct.pack("<10I", nm, typ, 0, 0, off + len(body), len(data), link, info, 4, ent))
            body += data
    shoff = off + len(body)
    shstrndx = len(sections) - 1
    ehdr = b"\x7fELF" + bytes([1, 1, 1, 0]) + b"\0" * 8
    ehdr += struct.pack("<HHIIIIIHHHHHH", 2, 8, 1, 0, 0, shoff, 0, 52, 0, 0, 40, len(sections), shstrndx)
    path.write_bytes(ehdr + body + b"".join(sections))


FUNC = 0x80100100


def msg_chunk(payload):
    return chunk_bytes(0, 0x80153000, "..\\MESS\\X.MSG", payload)


def forms_payload():
    """One word or pair per representation of FUNC, each in its own 16-byte window of zeros."""
    lo, hi = FUNC & 0xFFFF, FUNC >> 16
    windows = [
        [FUNC, 0, 0, 0],                                  # aligned
        [0x40000000 | (FUNC & 0xFFFFFF), 0, 0, 0],        # tagged (the STG tag form)
        [0x00000000 | (FUNC & 0xFFFFFF), 0, 0, 0],        # kuseg
        [0xA0000000 | (FUNC & 0xFFFFFF), 0, 0, 0],        # kseg1
        [lo << 16, hi, 0, 0],                             # unaligned: the u32 at an offset of 2 mod 4
        [hi, 0, 0, lo << 16 >> 16],                       # split: hi in halfword 0, lo in halfword 6 of the window
    ]
    return words(*[w for win in windows for w in win])


def callback_archive(tmp_path, extra_words=()):
    (tmp_path / "X.BIN").write_bytes(archive_bytes(extra=[msg_chunk(forms_payload() + words(*extra_words))]))
    return datawalk.load_archive(tmp_path / "X.BIN")


def per_form(hits):
    """{(set name, form): words} from a scan's {(set name, form, address): words}."""
    out = collections.Counter()
    for (name, form, _), n in hits.items():
        out[name, form] += n
    return out


def test_scan_forms_counts_each_representation_once():
    hits = datawalk.scan_forms(forms_payload(), {"func": {FUNC}, "func-decoy": {FUNC ^ datawalk.DECOY_BIT}})
    assert per_form(hits) == {("func", f): 1 for f in datawalk.FORMS}
    assert {a for (_, _, a) in hits} == {FUNC}


def test_scan_forms_skip_and_decoy():
    hits = datawalk.scan_forms(forms_payload(), {"func": {FUNC}}, skip=lambda a: a == FUNC)
    assert not hits
    hits = datawalk.scan_forms(forms_payload(), {"decoy": {FUNC ^ datawalk.DECOY_BIT}})
    assert not hits


def test_callbacks_known_match(tmp_path):
    elf = tmp_path / "main.elf"
    make_elf(elf, [("func_%08X" % FUNC, FUNC, "FUNC"), ("D_80010020", 0x80010020, "OBJECT")])
    arch = callback_archive(tmp_path)
    out = io.StringIO()
    hits = datawalk.callbacks([arch], out, [elf], "partial (test)")
    text = out.getvalue()
    assert "1 function entry addresses" in text and "1 main data symbols" in text and "coverage: partial (test)" in text
    line = next(l for l in text.splitlines() if l.startswith("  MSG  function-entry"))
    for form in datawalk.FORMS:
        assert "%s 1(1)/0(0)" % form in line
    assert "aligned: 0x80100100 func_80100100 x1" in text
    assert per_form(hits["MSG"])["func", "aligned"] == 1


def test_callbacks_ignore_a_target_inside_a_data_chunk_of_the_archive(tmp_path):
    inside = EBD_BASE + 0x10          # inside the archive's EBD chunk, which is loaded there
    elf = tmp_path / "main.elf"
    make_elf(elf, [("func_%08X" % inside, inside, "FUNC")])
    arch = callback_archive(tmp_path, extra_words=[inside])
    out = io.StringIO()
    hits = datawalk.callbacks([arch], out, [elf], "partial (test)")
    assert not hits["MSG"]


def test_cli_callbacks_missing_explicit_elf_is_exit_2(adir, tmp_path, capsys):
    code = datawalk.main(["--archive-dir", str(adir), "X.BIN", "--walks", "idx", "--callbacks",
                          "--elf", str(tmp_path / "nonexistent.elf")])
    assert code == 2
    assert "no such ELF file" in capsys.readouterr().err
    assert datawalk.main(["--archive-dir", str(adir), "X.BIN", "--walks", "idx", "--callbacks", "--elf"]) == 2


def test_cli_callbacks_unusable_symbol_table_is_exit_2(adir, tmp_path, capsys):
    nosym = tmp_path / "nosym.elf"
    make_elf(nosym, symtab=False)
    empty = tmp_path / "empty.elf"
    make_elf(empty, [("not_a_function_or_data_symbol", 0x80100000, "OBJECT")])
    garbage = tmp_path / "garbage.elf"
    garbage.write_bytes(b"not an elf")
    for elf, what in ((nosym, "no symbol table"), (empty, "holds no function or data symbol"), (garbage, "garbage.elf")):
        code = datawalk.main(["--archive-dir", str(adir), "X.BIN", "--walks", "idx", "--callbacks", "--elf", str(elf)])
        assert code == 2
        assert what in capsys.readouterr().err


def make_build(tmp_path, n_bins=2, elfs=2):
    build = tmp_path / "build"
    (build / "ovl").mkdir(parents=True)
    make_elf(build / "main.elf", [("func_80011000", 0x80011000, "FUNC")])
    for i in range(n_bins):
        (build / "ovl" / ("%02d.bin" % i)).write_bytes(b"\0" * 4)
    for i in range(elfs):
        make_elf(build / "ovl" / ("%02d.elf" % i), [("func_8010%04X" % (i * 16), 0x80100000 + i * 16, "FUNC")])
    return build


def test_default_inventory_must_be_complete(adir, tmp_path, monkeypatch, capsys):
    monkeypatch.setattr(datawalk, "EXPECTED_OVERLAYS", 2)
    argv = ["--archive-dir", str(adir), "X.BIN", "--walks", "idx", "--callbacks"]
    build = make_build(tmp_path)
    code, out = run_cli(capsys, *argv, "--build-dir", str(build))
    assert code == 0
    assert "from 3 ELF files; coverage: full (main + 2 overlay ELF files)" in out
    (build / "ovl" / "01.elf").unlink()                       # an overlay payload whose ELF is missing
    assert datawalk.main(argv + ["--build-dir", str(build)]) == 2
    assert "missing overlay ELF files" in capsys.readouterr().err
    build = make_build(tmp_path / "b2", n_bins=1, elfs=1)        # the payload count is not the expected one
    assert datawalk.main(argv + ["--build-dir", str(build)]) == 2
    assert "expects 2" in capsys.readouterr().err
    (tmp_path / "b3").mkdir()
    assert datawalk.main(argv + ["--build-dir", str(tmp_path / "b3")]) == 2     # no main.elf


def test_explicit_elf_run_says_it_is_partial(adir, tmp_path, capsys):
    elf = tmp_path / "main.elf"
    make_elf(elf, [("func_80011000", 0x80011000, "FUNC")])
    code, out = run_cli(capsys, "--archive-dir", str(adir), "X.BIN", "--walks", "idx", "--callbacks", "--elf", str(elf))
    assert code == 0
    assert "coverage: partial (explicit --elf: 1 files" in out


def test_stg_failed_pab_range_or_alignment_withdraws_the_dependent_classes(adir):
    # r3 review: a non-null pA/pB failing its range/alignment test stays a typed position (candidate), is a finding and
    # withdraws what rests on the region bounds, whatever other pA/pB survives. Node 0's pA (+0x04) is a valid one.
    PB = STG_BASE + 0x38
    PA0 = STG_BASE + 0x04
    packed_off = 0x40000000 | (STG_BASE + 0x90 & 0xFFFFFF)       # the reviewer's word: +0x68 targets +0x90
    cases = {
        "unaligned pA": {0x34: STG_BASE + 0x81},
        "pA outside the chunk": {0x34: STG_BASE + 0x100000},
        "unaligned pB": {0x38: STG_BASE + 0x91},
        "pB outside the chunk": {0x38: STG_BASE + 0x100000},
    }
    for name, patches in cases.items():
        bad = STG_BASE + 0x34 if "pA" in name else PB
        for extra in ({}, {0x04: STG_BASE + 0x80}, {0x68: packed_off}, {0x04: STG_BASE + 0x80, 0x68: packed_off}):
            arch = patch_stg(adir, {**patches, **extra})
            (chunk, dec), = datawalk.walk(arch, "stg")
            assert any("leaves the chunk" in f and "node 1" in f for f in dec.findings), name
            assert bad in dec.cand_fields and bad not in dec.fields, name
            if 0x04 in extra:
                assert PA0 in dec.cand_fields and PA0 not in dec.fields, name     # the surviving one is withdrawn too
            assert not dec.nodes["stg-recarr"], name
            assert dec.packed == set() and dec.record_words == set(), name
            assert dec.packed_cand == {STG_BASE + 0x68, STG_BASE + 0x6C}, name
            counts = datawalk.classify_chunk(arch, chunk, dec)
            assert counts["cand-record"] == 0 and counts["packed-confirmed"] == 0, name
            assert counts["packed-candidate"] == 2, name
            # the sub[] words are tiled, so they stay confirmed
            assert set(dec.fields) == SUB_FIELDS, name


def test_stg_valid_pab_with_a_valid_packed_word_stays_confirmed_control(adir):
    # the same patches with an in-range pA: the reviewer's +0x90 packed word is only a candidate, the rest confirmed
    arch = patch_stg(adir, {0x68: 0x40000000 | (STG_BASE + 0x90 & 0xFFFFFF)})
    (chunk, dec), = datawalk.walk(arch, "stg")
    assert STG_BASE + 0x68 in dec.packed_cand and STG_BASE + 0x6C in dec.packed
    assert PA in dec.fields and dec.nodes["stg-recarr"] == {STG_BASE + 0x80}


def test_load_symbols_takes_a_named_global_as_main_data(tmp_path):
    """A global that was named (docs/naming.md) is no longer `D_<ADDR>`: the symbol files' data names say which symbols are data."""
    elf = tmp_path / "main.elf"
    make_elf(elf, [("func_80011000", 0x80011000, "FUNC"), ("D_80090000", 0x80090000, "OBJECT"), ("Zz_named", 0x80090010, "OBJECT"),
                   ("Zz_other", 0x80090020, "OBJECT"), ("Zz_ovl_window", 0x80120000, "OBJECT")])
    _, plain = datawalk.load_symbols([elf])
    assert plain == {0x80090000: {"D_80090000"}}
    _, named = datawalk.load_symbols([elf], {"Zz_named", "Zz_ovl_window"})
    assert named == {0x80090000: {"D_80090000"}, 0x80090010: {"Zz_named"}}      # not Zz_other (unnamed in the files), not outside the resident image
