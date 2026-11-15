"""Tests for tools/inventory.py, built entirely on synthetic archives (no game data)."""
import struct
import sys
from pathlib import Path

import pytest

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))
import inventory  # noqa: E402
import mmlarc  # noqa: E402

HDR = mmlarc.HEADER_SIZE

JR_RA = 0x03E00008           # jr $ra
ADDIU_SP_SP = 0x27BDFFE0     # addiu $sp, $sp, -0x20
NOP = 0x00000000             # sll $zero, $zero, 0 -- valid, but not a jr-ra/addiu-sp marker
NOT_AN_INSTRUCTION = 0x01020304  # decodes as invalid MIPS (checked below)


def test_not_an_instruction_is_actually_invalid():
    """Sanity check for the fixture data below: guards against rabbitizer ever changing its mind
    about what decodes, which would silently invalidate every "data" fixture in this file."""
    import rabbitizer
    assert not rabbitizer.Instruction(NOT_AN_INSTRUCTION, vram=0x80100000).isValid()
    assert rabbitizer.Instruction(JR_RA, vram=0x80100000).isValid()
    assert rabbitizer.Instruction(ADDIU_SP_SP, vram=0x80100000).isValid()


def code_payload(num_functions=4, words_per_function=16):
    """A synthetic payload that looks like real compiled code: `words_per_function` nops, ended by
    a stack-teardown/return pair, repeated `num_functions` times."""
    func = bytes(struct.pack("<I", NOP) * (words_per_function - 2)
                 + struct.pack("<I", ADDIU_SP_SP) + struct.pack("<I", JR_RA))
    return func * num_functions


def data_payload(num_words=64):
    """A synthetic payload that mostly fails to decode as MIPS at all -- stands in for the real
    IDX/MDT/STG/... chunks, which are binary data, not code."""
    return struct.pack(f"<{num_words}I", *([NOT_AN_INSTRUCTION] * num_words))


def make_header_bytes(ctype, size, sectors, param, path=b"", unknown_fields=None):
    if unknown_fields is None:
        unknown_fields = [0] * mmlarc.UNKNOWN_FIELD_COUNT
    buf = bytearray(HDR)
    struct.pack_into("<IIII", buf, 0, ctype, size, sectors, param)
    struct.pack_into(f"<{mmlarc.UNKNOWN_FIELD_COUNT}I", buf, mmlarc.UNKNOWN_FIELDS_OFFSET, *unknown_fields)
    field = path + b"\0"
    assert mmlarc.PATH_OFFSET + len(field) <= HDR
    buf[mmlarc.PATH_OFFSET : mmlarc.PATH_OFFSET + len(field)] = field
    return bytes(buf)


def make_sentinel_bytes():
    return make_header_bytes(mmlarc.SENTINEL_TYPE, 0, 0, 0)


def type0_chunk(path, param, payload):
    """One type-0 (code/data overlay) chunk: declared sectors, as-is, is the real stride. Real
    payloads are always sector-aligned; pad with zero words (like the real archives' own trailing
    padding) rather than require every fixture to hand-pick a sector-sized length."""
    padded_len = -(-len(payload) // HDR) * HDR or HDR
    payload = payload + b"\0" * (padded_len - len(payload))
    sectors = 1 + len(payload) // HDR
    return make_header_bytes(0, len(payload), sectors, param, path=path) + payload


def write_archive(tmp_path, name, *chunks):
    archive = tmp_path / name
    archive.write_bytes(b"".join(chunks) + make_sentinel_bytes())
    return archive


# --- is_progbin_path: the CODE/DATA path rule ---


@pytest.mark.parametrize("path,expected", [
    (rb"..\PROGBIN\R3_ST00.BIN".decode(), True),
    (rb"..\progbin\r3_st06.bin".decode(), True),
    ("../progbin/r3_st06.bin", True),           # forward slashes (not observed, but must not matter)
    (rb"..\PLBIN\PL00R03S.PBD".decode(), False),     # wrong directory
    (rb"..\PROGBIN\R3_ST00.PBD".decode(), False),    # right directory, wrong extension
    (rb"..\SCR\PROGBIN.BIN".decode(), False),        # "progbin" only as a filename, not a directory
])
def test_is_progbin_path(path, expected):
    assert inventory.is_progbin_path(path) == expected


# --- content_code_score: the content cross-check ---


def test_content_code_score_high_for_code_like_payload():
    score = inventory.content_code_score(code_payload(), 0x80100000)
    assert score >= inventory.CONTENT_CODE_MIN_PER_KIB


def test_content_code_score_low_for_data_like_payload():
    score = inventory.content_code_score(data_payload(), 0x80100000)
    assert score <= inventory.CONTENT_DATA_MAX_PER_KIB


def test_content_code_score_empty_payload_is_zero():
    assert inventory.content_code_score(b"", 0x80100000) == 0.0


# --- leading_pointer_run / executable_prefix_ok / classify_entry_table: pointer tables vs. code ---
#
# A pointer table's entries decode as "valid MIPS" just as densely as real code (any in-range
# address starting 0x80 shares its top 6 bits with the `lb` opcode, which accepts any operand bits)
# -- and a *short* table followed by real code dilutes a whole-window check and lets that trailing
# code supply its own prologue marker. Both are real archive failure modes (st01 etc.: a short
# table then code; shl_02/shl_0b: an invalid word 0 before real code), not just theoretical -- these
# fixtures reproduce both shapes.


def pointer_table_payload(vram, size, num_words=64, step=None):
    """A synthetic payload whose leading `num_words` words are 4-byte-aligned addresses spread
    across `vram..vram+size` -- stands in for a real leading function-pointer/jump table, not
    disguised as instructions."""
    if step is None:
        step = max(4, (size // num_words) & ~0x3)
    words = [(vram + (i * step) % size) & ~0x3 for i in range(num_words)]
    return struct.pack(f"<{num_words}I", *words) + b"\0" * 64


def pointer_table_then_code_payload(vram, size, num_header_words=1, num_pointers=11):
    """`num_header_words` non-pointer words, then `num_pointers` consecutive in-range pointers,
    then genuine code -- the real st01 shape (1 header word, 11 pointers at payload offsets 4-44,
    then code), which a whole-window check misses because the trailing code dilutes the pointer
    fraction and supplies a prologue marker of its own."""
    header = struct.pack(f"<{num_header_words}I", *([NOP] * num_header_words))
    ptrs = struct.pack(f"<{num_pointers}I", *[(vram + i * 4) & ~0x3 for i in range(num_pointers)])
    return header + ptrs + code_payload()


SHL_UNIT_SIZE = 4096  # a real SHL unit size (2048 or 4096 bytes), not an arbitrary small fixture

# jr $zero -- a register-indirect jump through the zero register: decodes as valid MIPS, but
# execution goes nowhere useful, and (like every other SPECIAL word this small) it's also
# indistinguishable from a plain degenerate header value. The real shl_05 shape.
JR_ZERO = 0x00000008
# jalr $zero, $zero -- likewise a jump, and likewise a degenerate small value. The real shl_06 shape.
JALR_ZERO = 0x00000009
# syscall -- a trap/exception instruction, again also a degenerate small value. The real shl_09 shape.
SYSCALL = 0x0000000C
# break -- likewise. The real shl_0a shape.
BREAK = 0x0000000D
# srlv $zero,$zero,$zero -- a completely ordinary, non-branching, non-trapping SPECIAL mnemonic that
# a degenerate small value can still happen to decode as (the real shl_03 shape) -- proves the
# degenerate-word rejection isn't just piggybacking on the branch/jump/trap check.
DEGENERATE_NON_CONTROL_WORD = 0x00000006


def word0_then_marker_payload(word0, size=SHL_UNIT_SIZE):
    """`word0` at offset 0, then a genuine stack-teardown/return marker immediately at word 1
    (offset 4), padded to a real SHL unit size -- the shape shared by all 12 real SHL units (their
    first stack marker is always at word 1, never later), used to test that a bad or degenerate word
    0 alone is enough to reject `code`, regardless of what follows."""
    payload = struct.pack("<I", word0) + struct.pack("<II", ADDIU_SP_SP, JR_RA)
    assert len(payload) <= size
    return payload + b"\0" * (size - len(payload))


def invalid_word0_then_code_payload():
    """An undecodable word at offset 0, then a genuine stack marker immediately at word 1 (offset
    4), at a real SHL unit size -- the real shl_02/shl_0b shape. `code` requires word 0 itself to be
    a valid, non-pointer instruction, so this must not classify as `code` either."""
    return word0_then_marker_payload(NOT_AN_INSTRUCTION)


def early_prologue_code_payload():
    """Genuine code whose own word 0 *is* the stack-adjust prologue marker -- a non-degenerate,
    non-zero instruction, unlike every real SHL unit's word 0 (a degenerate per-unit header value,
    see DEGENERATE_SPECIAL_WORD_MAX), which is why no real archive currently produces plain `code`.
    Demonstrates the classifier can still say `code` when a payload genuinely starts with one, used
    instead of the default `code_payload()` fixture (whose first marker is much further in) for
    checks that must see a prologue within MAX_PROLOGUE_PREFIX_WORDS."""
    return struct.pack("<II", ADDIU_SP_SP, JR_RA) * 4


def test_leading_pointer_run_long_for_full_window_table():
    payload = pointer_table_payload(0x80100000, 0x20000)
    run = inventory.leading_pointer_run(payload, 0x80100000, 0x20000)
    assert run >= inventory.MIN_POINTER_TABLE_RUN


def test_leading_pointer_run_zero_for_code_like_payload():
    payload = code_payload()
    assert inventory.leading_pointer_run(payload, 0x80100000, len(payload)) == 0


def test_leading_pointer_run_finds_short_table_after_one_header_word():
    payload = pointer_table_then_code_payload(0x80100000, 0x20000, num_header_words=1, num_pointers=11)
    assert inventory.leading_pointer_run(payload, 0x80100000, 0x20000) == 11


def test_leading_pointer_run_zero_when_header_longer_than_allowed():
    """More non-pointer header words than MAX_POINTER_TABLE_HEADER_WORDS allows: the run must not
    be found, even though a real pointer run follows -- bounding how far the header search looks is
    the point, not just finding pointers anywhere in the window."""
    payload = pointer_table_then_code_payload(
        0x80100000, 0x20000, num_header_words=inventory.MAX_POINTER_TABLE_HEADER_WORDS + 1, num_pointers=11)
    assert inventory.leading_pointer_run(payload, 0x80100000, 0x20000) == 0


def test_executable_prefix_ok_true_for_code_from_byte_zero():
    payload = early_prologue_code_payload()
    assert inventory.executable_prefix_ok(payload, 0x80100000, len(payload))


def test_executable_prefix_ok_false_for_invalid_word_zero():
    payload = invalid_word0_then_code_payload()
    assert not inventory.executable_prefix_ok(payload, 0x800D8800, len(payload))


def test_executable_prefix_ok_true_once_invalid_word_zero_replaced_with_valid_instruction():
    """Same payload and marker position as the rejection above, but word 0 replaced with a valid,
    non-degenerate fall-through instruction: proves the rejection is specifically about word 0's own
    validity, not some other accidental property of the fixture (size, marker position, ...)."""
    bad = invalid_word0_then_code_payload()
    fixed = struct.pack("<I", ADDIU_SP_SP) + bad[4:]
    assert inventory.executable_prefix_ok(fixed, 0x800D8800, len(fixed))


@pytest.mark.parametrize("word0", [JR_ZERO, JALR_ZERO, SYSCALL, BREAK])
def test_executable_prefix_ok_false_for_control_or_trap_word_zero(word0):
    """The real shl_05/shl_06 (register jump through $zero -- the stack marker at word 1 sits in the
    jump's delay slot, so execution never reaches it) and shl_09/shl_0a (trap/exception instruction)
    shapes: word 0 decodes as *valid* MIPS, but must still be rejected -- it doesn't fall through the
    way a real prologue's first word does."""
    payload = word0_then_marker_payload(word0)
    assert not inventory.executable_prefix_ok(payload, 0x800D8800, len(payload))


def test_executable_prefix_ok_false_for_degenerate_non_control_word_zero():
    """The real shl_03 shape: word 0 is a degenerate small value that happens to decode as an
    ordinary, non-branching, non-trapping mnemonic (srlv). Must still be rejected -- a small value
    that fails to trigger the branch/jump/trap check by coincidence is not thereby a real
    instruction; the earlier, narrower branch/jump/trap-only check let exactly this slip through as
    `code` for 6 of the 12 real SHL units before the degenerate-word check was generalized to word 0
    regardless of which mnemonic it happens to decode as."""
    payload = word0_then_marker_payload(DEGENERATE_NON_CONTROL_WORD)
    assert not inventory.executable_prefix_ok(payload, 0x800D8800, len(payload))


def test_executable_prefix_ok_false_without_nearby_prologue():
    """Valid instructions throughout, but no jr $ra / addiu $sp,$sp,N within the first
    MAX_PROLOGUE_PREFIX_WORDS words -- like the real st18, this can't confirm an executable prefix."""
    padding = struct.pack(f"<{inventory.MAX_PROLOGUE_PREFIX_WORDS}I",
                           *([NOP] * inventory.MAX_PROLOGUE_PREFIX_WORDS))
    payload = padding + code_payload()
    assert not inventory.executable_prefix_ok(payload, 0x80100000, len(payload))


def test_classify_entry_table_rejects_stage_range_pointer_table_as_code():
    """A full-window stage-vram pointer table (like the real support unit) must not be
    misclassified as `code` just because its leading words decode as valid MIPS."""
    payload = pointer_table_payload(0x80100000, 0x20000)
    assert inventory.classify_entry_table(payload, 0x80100000, 0x20000) == "pointer_table"


def test_classify_entry_table_rejects_shl_range_pointer_table_as_code():
    """Same check at the small SHL vram/size range -- a full-window in-range leading run must be
    rejected as `code` there too, not just for large stage units."""
    payload = pointer_table_payload(0x800D8800, 4096)
    assert inventory.classify_entry_table(payload, 0x800D8800, 4096) == "pointer_table"


def test_classify_entry_table_rejects_short_table_then_code_as_code():
    """The real st01 failure: a short pointer table diluted by trailing code must not read as
    `code` just because the whole window's pointer fraction is low and the trailing code supplies
    a prologue marker."""
    payload = pointer_table_then_code_payload(0x80100000, 0x20000, num_header_words=1, num_pointers=11)
    assert inventory.classify_entry_table(payload, 0x80100000, 0x20000) == "pointer_table"


def test_classify_entry_table_rejects_invalid_word0_then_code_as_code():
    """The real shl_02/shl_0b shape: an SHL-sized payload with an undecodable header word before
    real code. Not `code` (no executable prefix from offset 0), and not `header_word_then_code`
    either -- an undecodable word isn't a verified "degenerate small value" header, it's simply
    unestablished, so this stays `unknown`."""
    payload = invalid_word0_then_code_payload()
    assert inventory.classify_entry_table(payload, 0x800D8800, len(payload)) == "unknown"


@pytest.mark.parametrize("word0", [JR_ZERO, JALR_ZERO, SYSCALL, BREAK, DEGENERATE_NON_CONTROL_WORD])
def test_classify_entry_table_routes_degenerate_word0_then_code_to_header_word_then_code(word0):
    """The real shape of all 12 SHL units, regardless of which mnemonic their degenerate word 0
    happens to decode as (control/trap, like shl_05/06/09/0a, or an ordinary one, like shl_03's
    srlv): must land on `header_word_then_code`, uniformly -- never plain `code` (the bug this round
    fixed: 6 of 12 real SHL units slipped through as `code` because their degenerate word 0 decoded
    to a mnemonic that isn't a branch/jump/trap, so the earlier, narrower check didn't catch it)."""
    payload = word0_then_marker_payload(word0)
    assert inventory.classify_entry_table(payload, 0x800D8800, len(payload)) == "header_word_then_code"


def test_classify_entry_table_accepts_genuine_code():
    payload = early_prologue_code_payload()
    assert inventory.classify_entry_table(payload, 0x80100000, len(payload)) == "code"


def test_classify_entry_table_unknown_for_plain_data():
    payload = data_payload()
    assert inventory.classify_entry_table(payload, 0x80100000, len(payload)) == "unknown"


# --- derive_id ---


@pytest.mark.parametrize("path,expected_id", [
    (r"..\PROGBIN\R3_ST00.BIN", "st00"),
    (r"..\progbin\r3_st1e.bin", "st1e"),
    (r"..\progbin\r3_shl02.bin", "shl_02"),
    (r"..\progbin\r3_sup.bin", "support"),
])
def test_derive_id(path, expected_id):
    assert inventory.derive_id(path) == expected_id


# --- gather_units: dedup by SHA-1, occurrence tracking ---


def test_gather_units_dedups_identical_payload_across_archives(tmp_path):
    payload = code_payload()
    write_archive(tmp_path, "A.BIN", type0_chunk(rb"..\PROGBIN\R3_ST00.BIN", 0x80100000, payload))
    write_archive(tmp_path, "B.BIN", type0_chunk(rb"..\PROGBIN\R3_ST00.BIN", 0x80100000, payload))

    units = inventory.gather_units(tmp_path)
    assert len(units) == 1
    (unit,) = units.values()
    assert [o.archive for o in unit.occurrences] == ["A.BIN", "B.BIN"]
    assert unit.is_code


def test_gather_units_keeps_distinct_payloads_separate(tmp_path):
    write_archive(tmp_path, "A.BIN", type0_chunk(rb"..\PROGBIN\R3_ST00.BIN", 0x80100000, code_payload(4)))
    write_archive(tmp_path, "B.BIN", type0_chunk(rb"..\PROGBIN\R3_ST01.BIN", 0x80100000, code_payload(5)))

    units = inventory.gather_units(tmp_path)
    assert len(units) == 2


def test_gather_units_ignores_non_type0_chunks(tmp_path):
    # a type-1 chunk (texture) at the same vram-looking param must not be picked up as an overlay
    other = make_header_bytes(3, 0, 1, 0x80100000, path=rb"..\BG\CHAR\GAUGE01u.DAT")
    write_archive(tmp_path, "A.BIN", other)
    assert inventory.gather_units(tmp_path) == {}


def test_gather_units_allows_one_payload_under_several_paths(tmp_path):
    """Real archives do have byte-identical DATA payloads under two different PLBIN file names --
    that must be recorded, not rejected."""
    payload = data_payload()
    write_archive(tmp_path, "A.BIN", type0_chunk(rb"..\PLBIN\PL00R03S.PBD", 0x800DC880, payload))
    write_archive(tmp_path, "B.BIN", type0_chunk(rb"..\PLBIN\PL00R06S.PBD", 0x800DC880, payload))

    units = inventory.gather_units(tmp_path)
    assert len(units) == 1
    (unit,) = units.values()
    assert unit.paths == [rb"..\PLBIN\PL00R03S.PBD".decode(), rb"..\PLBIN\PL00R06S.PBD".decode()]
    assert unit.path == rb"..\PLBIN\PL00R03S.PBD".decode()  # canonical = lexicographically smallest


def test_gather_units_rejects_same_hash_different_vram(tmp_path):
    payload = code_payload()
    write_archive(tmp_path, "A.BIN", type0_chunk(rb"..\PROGBIN\R3_ST00.BIN", 0x80100000, payload))
    write_archive(tmp_path, "B.BIN", type0_chunk(rb"..\PROGBIN\R3_ST00.BIN", 0x80200000, payload))
    with pytest.raises(ValueError, match="inconsistent vram/size"):
        inventory.gather_units(tmp_path)


def test_gather_units_rejects_payload_that_is_code_under_one_path_and_data_under_another(tmp_path):
    payload = code_payload()
    write_archive(tmp_path, "A.BIN", type0_chunk(rb"..\PROGBIN\R3_ST00.BIN", 0x80100000, payload))
    write_archive(tmp_path, "B.BIN", type0_chunk(rb"..\PLBIN\PL00R00S.PBD", 0x80100000, payload))
    with pytest.raises(ValueError, match="CODE under some of its paths and DATA under others"):
        inventory.gather_units(tmp_path)


# --- build_report: classification cross-check, ids, determinism ---


def _synthetic_disc(tmp_path):
    """31 stage + 12 shl + 1 support CODE units, plus a couple of DATA units that share the stage
    and SHL vram ranges -- a small stand-in for the real 44 code / 368 data split."""
    for i in range(31):
        write_archive(tmp_path, f"ST{i:02d}.BIN",
                      type0_chunk(rf"..\PROGBIN\R3_ST{i:02d}.BIN".encode(), 0x80100000, code_payload(4 + i)))
    for i in range(12):
        write_archive(tmp_path, f"ARM{i:02d}R.BIN",
                      type0_chunk(rf"..\progbin\r3_shl{i:02d}.bin".encode(), 0x800D8800, code_payload(40 + i)))
    write_archive(tmp_path, "SUPPORT.BIN",
                  type0_chunk(rb"..\progbin\r3_sup.bin", 0x801D8000, code_payload(60)))
    write_archive(tmp_path, "ST00_00.BIN",
                  type0_chunk(rb"..\SCR\DATA\ST00.HED", 0x8013A000, data_payload()))
    write_archive(tmp_path, "INIT_DAT.BIN",
                  type0_chunk(rb"..\PLBIN\PL00M00S.PBD", 0x800D9D00, data_payload(128)))


def test_build_report_classifies_and_counts(tmp_path):
    _synthetic_disc(tmp_path)
    report = inventory.build_report(tmp_path)

    assert len(report.code_units) == 31 + 12 + 1
    kinds = [inventory.KNOWN_CODE_VRAM[u.vram] for _id, u in report.code_units]
    assert kinds.count("stage") == 31
    assert kinds.count("shl") == 12
    assert kinds.count("support") == 1

    assert set(report.data_groups.keys()) == {0x8013A000, 0x800D9D00}


def test_build_report_ids_are_unique_and_expected(tmp_path):
    _synthetic_disc(tmp_path)
    report = inventory.build_report(tmp_path)
    ids = [unit_id for unit_id, _u in report.code_units]
    assert len(ids) == len(set(ids))
    assert "st00" in ids and "st30" in ids
    assert "shl_00" in ids and "shl_11" in ids
    assert "support" in ids


def test_build_report_rejects_unexpected_code_vram(tmp_path):
    write_archive(tmp_path, "A.BIN",
                  type0_chunk(rb"..\PROGBIN\R3_ST99.BIN", 0x80300000, code_payload()))
    with pytest.raises(ValueError, match="not one of the known code vrams"):
        inventory.build_report(tmp_path)


def test_build_report_rejects_progbin_payload_that_fails_content_check(tmp_path):
    """A PROGBIN/*.BIN chunk whose bytes don't actually look like code must not be silently
    accepted as CODE -- the whole point of the content cross-check."""
    write_archive(tmp_path, "A.BIN",
                  type0_chunk(rb"..\PROGBIN\R3_ST00.BIN", 0x80100000, data_payload(64)))
    with pytest.raises(ValueError, match="score below the content-check CODE floor"):
        inventory.build_report(tmp_path)


def test_build_report_rejects_non_progbin_payload_that_passes_content_check(tmp_path):
    """A non-PROGBIN chunk that happens to look exactly like code must not be silently accepted as
    DATA either -- surfaced, not swept under the rug."""
    write_archive(tmp_path, "A.BIN",
                  type0_chunk(rb"..\PLBIN\PL00R00S.PBD", 0x800DC880, code_payload()))
    with pytest.raises(ValueError, match="score above the content-check DATA ceiling"):
        inventory.build_report(tmp_path)


def test_build_report_and_render_are_deterministic_across_reruns(tmp_path):
    _synthetic_disc(tmp_path)
    report1 = inventory.build_report(tmp_path)
    yaml1 = inventory.render_yaml(report1)
    md1 = inventory.render_markdown(report1)

    report2 = inventory.build_report(tmp_path)
    yaml2 = inventory.render_yaml(report2)
    md2 = inventory.render_markdown(report2)

    assert yaml1 == yaml2
    assert md1 == md2


def test_render_yaml_reports_actual_vs_expected_counts(tmp_path):
    _synthetic_disc(tmp_path)
    report = inventory.build_report(tmp_path)
    doc = __import__("yaml").safe_load(inventory.render_yaml(report))
    assert doc["actual"] == {"total": 44, "stage": 31, "shl": 12, "support": 1}
    assert doc["expected"] == doc["actual"]  # this synthetic disc matches CLAUDE.md's real counts
    assert len(doc["units"]) == 44


def test_render_markdown_notes_a_mismatch_against_expected(tmp_path):
    """Drop one stage unit from the synthetic disc: the doc must say so instead of quietly
    reporting a wrong total as if it matched."""
    _synthetic_disc(tmp_path)
    # remove one of the 31 stage archives so the actual count no longer matches CLAUDE.md's 31
    (tmp_path / "ST30.BIN").unlink()
    report = inventory.build_report(tmp_path)
    md = inventory.render_markdown(report)
    assert "does NOT match CLAUDE.md" in md


# --- stage names (m7-stageenum1) ---------------------------------------------------------------------

def test_stage_names_come_from_the_header_one_per_stage_index():
    names = inventory.stage_names()
    assert sorted(names) == list(range(0x1F))        # 31 stage units, STAGE_COUNT left out
    assert names[0x0D] == "STAGE_BOAT_SHOP" and names[0x1C] == "STAGE_ART_MUSEUM"
    assert len(set(names.values())) == 31             # the shared save labels get distinct names


def test_stage_name_is_for_stage_units_only():
    names = {0x0D: "STAGE_BOAT_SHOP"}
    assert inventory.stage_name("st0d", "stage", names) == "STAGE_BOAT_SHOP"
    assert inventory.stage_name("st0e", "stage", names) is None
    assert inventory.stage_name("shl_0d", "shl", names) is None
    assert inventory.stage_name("support", "support", names) is None


def test_the_committed_overlay_config_names_every_stage_unit_from_the_header():
    doc = __import__("yaml").safe_load((inventory.ROOT / "config" / "overlays.us.yaml").read_text())
    names = inventory.stage_names()
    for u in doc["units"]:
        if u["kind"] == "stage":
            assert u["name"] == names[int(u["id"][2:], 16)], u["id"]
        else:
            assert "name" not in u, u["id"]
