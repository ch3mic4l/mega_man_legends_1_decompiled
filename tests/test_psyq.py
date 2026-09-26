"""Tests for tools/psyq_sigs.py and tools/psyq_detect.py, built entirely on synthetic fixtures --
no game bytes, no real lab313ru/psx_psyq_signatures data (docs/legal.md). Signature entries are
hand-built dataclasses or small synthetic JSON files; MIPS code is hand-encoded, not extracted."""
import json
import struct
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))
import psyq_detect  # noqa: E402
import psyq_sigs  # noqa: E402

# --- synthetic MIPS encoding (not extracted from any game file) --------------------------------

J_OP, JAL_OP, ADDIU_OP, ORI_OP, LUI_OP, LW_OP, BEQ_OP = 0x02, 0x03, 0x09, 0x0D, 0x0F, 0x23, 0x04
T0, T1, SP, GP, RA, A0, ZERO = 8, 9, 29, 28, 31, 4, 0


def encode_j(opcode: int, target: int) -> int:
    return (opcode << 26) | ((target >> 2) & 0x03FFFFFF)


def encode_i(opcode: int, rs: int, rt: int, imm: int) -> int:
    return (opcode << 26) | (rs << 21) | (rt << 16) | (imm & 0xFFFF)


def encode_jalr(rs: int, rd: int = RA) -> int:
    return (rs << 21) | (rd << 11) | 0x09  # SPECIAL, funct=jalr


def encode_jr(rs: int) -> int:
    return (rs << 21) | 0x08  # SPECIAL, funct=jr


def code_of(words: list) -> bytes:
    return struct.pack(f"<{len(words)}I", *words)


# --- psyq_sigs: signature format parsing --------------------------------------------------------


def test_version_label():
    assert psyq_sigs.version_label("400") == "4.0.0"
    assert psyq_sigs.version_label("260") == "2.6.0"
    assert psyq_sigs.version_label("3610") == "3.6.10"


def test_version_label_rejects_non_squashed_name():
    import pytest
    with pytest.raises(ValueError, match="squashed"):
        psyq_sigs.version_label("v4.0")
    with pytest.raises(ValueError, match="squashed"):
        psyq_sigs.version_label("40")


def test_is_generated_label_matches_own_offset():
    assert psyq_sigs._is_generated_label("loc_50", 0x50) is True
    assert psyq_sigs._is_generated_label("text_84", 0x84) is True


def test_is_generated_label_rejects_mismatched_offset():
    # a loc_/text_-shaped name whose hex suffix does NOT equal its own offset is a real symbol
    # that merely looks like one of MipsDis's auto labels -- must not be filtered out.
    assert psyq_sigs._is_generated_label("loc_50", 0x51) is False


def test_is_generated_label_excludes_offset_zero_too():
    # an object's start is not itself evidence of an exported function -- loc_0/text_0 must be
    # filtered just like any other MipsDis auto-generated label (psyq-r1-review.md finding 4).
    assert psyq_sigs._is_generated_label("loc_0", 0) is True
    assert psyq_sigs._is_generated_label("text_0", 0) is True


def test_is_generated_label_keeps_real_symbol_at_offset_zero():
    # a real exported symbol at offset 0 that merely resembles the shape (no loc_/text_ prefix in
    # this game's signature snapshot) is never excluded, regardless of offset.
    assert psyq_sigs._is_generated_label("SomeExportedFunc", 0) is False
    assert psyq_sigs._is_generated_label("GsU_00000000", 0) is False


def test_is_generated_label_ignores_non_hex_suffix():
    assert psyq_sigs._is_generated_label("loc_zzz", 0x10) is False


def test_parse_sig_string():
    pattern, mask = psyq_sigs.parse_sig_string("01 02 ?? 04")
    assert pattern == bytes([0x01, 0x02, 0x00, 0x04])
    assert mask == bytes([1, 1, 0, 1])


def test_concrete_runs():
    pattern, mask = psyq_sigs.parse_sig_string("01 02 ?? 04 05")
    runs = psyq_sigs._concrete_runs(pattern, mask)
    assert runs == [(0, bytes([0x01, 0x02])), (3, bytes([0x04, 0x05]))]


def test_concrete_runs_no_wildcards_is_one_run():
    pattern, mask = psyq_sigs.parse_sig_string("01 02 03")
    assert psyq_sigs._concrete_runs(pattern, mask) == [(0, bytes([0x01, 0x02, 0x03]))]


def test_concrete_runs_all_wildcards_is_empty():
    pattern, mask = psyq_sigs.parse_sig_string("?? ?? ??")
    assert psyq_sigs._concrete_runs(pattern, mask) == []


def test_longest_concrete_run_picks_longest_and_caps_at_anchor_max():
    runs = [(0, bytes([1, 2])), (3, bytes(range(1, 11)))]  # second run is 10 bytes long
    offset, anchor = psyq_sigs._longest_concrete_run(runs)
    assert offset == 3
    assert anchor == bytes(range(1, 1 + psyq_sigs.ANCHOR_MAX))  # capped to ANCHOR_MAX bytes


def test_longest_concrete_run_empty():
    assert psyq_sigs._longest_concrete_run([]) == (0, b"")


def test_build_labels_filters_generated_and_sizes_by_next_real_label():
    raw = [{"name": "Foo", "offset": 0}, {"name": "loc_10", "offset": 16}, {"name": "Bar", "offset": 32}]
    labels = psyq_sigs._build_labels(raw, length=48)
    assert labels == [
        psyq_sigs.Label(name="Foo", offset=0, size=32),
        psyq_sigs.Label(name="Bar", offset=32, size=16),
    ]


# --- psyq_sigs: loading real-shaped JSON from a synthetic sigs_dir -------------------------------


def test_load_entries_from_synthetic_sigs_dir(tmp_path):
    vdir = tmp_path / "260"
    vdir.mkdir()
    (vdir / "TESTLIB.LIB.json").write_text(json.dumps([
        {
            "name": "MOD1.OBJ",
            "sig": "01 02 03 04 ?? ?? 07 08 09 0a 0b 0c 0d 0e 0f 10",
            "labels": [{"name": "Func1", "offset": 0}, {"name": "loc_8", "offset": 8}],
        },
        {"name": "MOD2.OBJ", "xbss": 4},  # BSS-only: no code, must be skipped
        {"name": "MOD3.OBJ", "sig": "?? ?? ?? ??", "labels": []},  # nothing concrete to anchor on: skipped
    ]))

    entries = psyq_sigs.load_entries(sigs_dir=tmp_path)

    assert len(entries) == 1  # MOD2 (xbss) and MOD3 (all-wildcard) both dropped
    e = entries[0]
    assert e.version == "260"
    assert e.library == "TESTLIB.LIB"
    assert e.module == "MOD1.OBJ"
    assert e.length == 16
    assert e.labels == [psyq_sigs.Label(name="Func1", offset=0, size=16)]  # loc_8 filtered out
    # longest concrete run is the trailing 10-byte run at offset 6, capped to ANCHOR_MAX(8) bytes
    assert e.anchor_offset == 6
    assert e.anchor == bytes([0x07, 0x08, 0x09, 0x0A, 0x0B, 0x0C, 0x0D, 0x0E])


def test_load_entries_filters_by_version_and_library(tmp_path):
    for vname in ("260", "400"):
        vdir = tmp_path / vname
        vdir.mkdir()
        (vdir / "A.LIB.json").write_text(json.dumps(
            [{"name": "A.OBJ", "sig": "01 02 03 04", "labels": [{"name": "A", "offset": 0}]}]))
        (vdir / "B.LIB.json").write_text(json.dumps(
            [{"name": "B.OBJ", "sig": "05 06 07 08", "labels": [{"name": "B", "offset": 0}]}]))

    only_400 = psyq_sigs.load_entries(sigs_dir=tmp_path, versions={"400"})
    assert {e.version for e in only_400} == {"400"}
    assert {e.library for e in only_400} == {"A.LIB", "B.LIB"}

    only_a = psyq_sigs.load_entries(sigs_dir=tmp_path, libraries={"A.LIB"})
    assert {e.library for e in only_a} == {"A.LIB"}
    assert {e.version for e in only_a} == {"260", "400"}


# --- psyq_sigs: masked/relocated matching --------------------------------------------------------


def _mk_sig_entry(sig: str, labels: list, *, version="400", library="LIBFOO.LIB", module="FOO.OBJ"):
    pattern, mask = psyq_sigs.parse_sig_string(sig)
    runs = psyq_sigs._concrete_runs(pattern, mask)
    anchor_offset, anchor = psyq_sigs._longest_concrete_run(runs)
    return psyq_sigs.SigEntry(version=version, library=library, module=module, pattern=pattern,
                               runs=runs, length=len(pattern), labels=labels,
                               anchor_offset=anchor_offset, anchor=anchor)


def test_scan_matches_despite_wildcarded_relocated_bytes():
    # bytes 4-5 stand in for a relocated call target -- unknown at signature-authoring time, so any
    # value there must still match.
    entry = _mk_sig_entry("01 02 03 04 ?? ?? 07 08", [psyq_sigs.Label(name="Foo", offset=0, size=8)])
    index = psyq_sigs.build_index([entry])
    haystack = bytes([0x00, 0x01, 0x02, 0x03, 0x04, 0xAB, 0xCD, 0x07, 0x08, 0x00])
    hits = psyq_sigs.scan(haystack, index)
    assert len(hits) == 1
    assert hits[0].start == 1
    assert hits[0].entry is entry


def test_scan_rejects_mismatched_concrete_byte():
    entry = _mk_sig_entry("01 02 03 04 ?? ?? 07 08", [psyq_sigs.Label(name="Foo", offset=0, size=8)])
    index = psyq_sigs.build_index([entry])
    haystack = bytes([0x01, 0x02, 0x03, 0x05, 0xAB, 0xCD, 0x07, 0x08])  # byte 3 differs: 05 not 04
    assert psyq_sigs.scan(haystack, index) == []


def test_scan_finds_multiple_versions_of_identical_bytes():
    # the same object linked unchanged across two SDK snapshots: both should match at the same spot.
    e260 = _mk_sig_entry("AA BB CC DD", [psyq_sigs.Label(name="Foo", offset=0, size=4)], version="260")
    e400 = _mk_sig_entry("AA BB CC DD", [psyq_sigs.Label(name="Foo", offset=0, size=4)], version="400")
    index = psyq_sigs.build_index([e260, e400])
    hits = psyq_sigs.scan(bytes([0xAA, 0xBB, 0xCC, 0xDD]), index)
    assert {h.entry.version for h in hits} == {"260", "400"}
    assert all(h.start == 0 for h in hits)


def test_scan_does_not_run_past_haystack_end():
    entry = _mk_sig_entry("01 02 03 04", [psyq_sigs.Label(name="Foo", offset=0, size=4)])
    index = psyq_sigs.build_index([entry])
    assert psyq_sigs.scan(bytes([0x01, 0x02, 0x03]), index) == []  # too short to hold the pattern


# --- psyq_detect: overlap resolution --------------------------------------------------------------


def _mk_entry(length, *, library="LIBFOO.LIB", module="FOO.OBJ", version="400", name="Foo"):
    return psyq_sigs.SigEntry(version=version, library=library, module=module,
                               pattern=b"\x00" * length, runs=[(0, b"\x00" * length)], length=length,
                               labels=[psyq_sigs.Label(name=name, offset=0, size=length)],
                               anchor_offset=0, anchor=b"\x00" * min(length, psyq_sigs.ANCHOR_MAX))


def test_group_slots_collects_candidates_at_same_position():
    e1 = _mk_entry(50, version="260")
    e2 = _mk_entry(50, version="400")
    hits = [psyq_sigs.Match(start=0, entry=e1), psyq_sigs.Match(start=0, entry=e2)]
    slots = psyq_detect.group_slots(hits)
    assert len(slots) == 1
    assert slots[0].start == 0 and slots[0].length == 50
    assert slots[0].candidates == [e1, e2]


def test_resolve_overlaps_prefers_longer_earlier_match():
    long_slot = psyq_detect.Slot(start=0, length=50, candidates=[_mk_entry(50, module="LONG.OBJ")])
    nested_slot = psyq_detect.Slot(start=10, length=10, candidates=[_mk_entry(10, module="SHORT.OBJ")])
    accepted, rejected = psyq_detect.resolve_overlaps([long_slot, nested_slot])
    assert accepted == [long_slot]
    assert rejected == [nested_slot]


def test_resolve_overlaps_accepts_non_overlapping_slots():
    a = psyq_detect.Slot(start=0, length=10, candidates=[_mk_entry(10, module="A.OBJ")])
    b = psyq_detect.Slot(start=10, length=10, candidates=[_mk_entry(10, module="B.OBJ")])
    accepted, rejected = psyq_detect.resolve_overlaps([b, a])  # out of order on purpose
    assert accepted == [a, b]  # re-sorted by start
    assert rejected == []


def test_resolve_overlaps_touching_but_not_overlapping_slots_both_accepted():
    a = psyq_detect.Slot(start=0, length=10, candidates=[_mk_entry(10, module="A.OBJ")])
    b = psyq_detect.Slot(start=10, length=5, candidates=[_mk_entry(5, module="B.OBJ")])
    accepted, rejected = psyq_detect.resolve_overlaps([a, b])
    assert accepted == [a, b]
    assert rejected == []


# --- psyq_detect: confident-range / gap detection --------------------------------------------------


def test_find_confident_range_spans_first_to_last_confident_match():
    hits = [
        psyq_sigs.Match(start=0, entry=_mk_entry(psyq_detect.MIN_CONFIDENT_LEN + 10)),
        psyq_sigs.Match(start=60, entry=_mk_entry(10)),  # too short to count as confident
        psyq_sigs.Match(start=100, entry=_mk_entry(psyq_detect.MIN_CONFIDENT_LEN + 5)),
    ]
    assert psyq_detect.find_confident_range(hits) == (0, 145)


def test_find_confident_range_none_when_no_confident_matches():
    hits = [psyq_sigs.Match(start=0, entry=_mk_entry(psyq_detect.MIN_CONFIDENT_LEN - 1))]
    assert psyq_detect.find_confident_range(hits) is None


def test_accepted_gaps_reports_uncovered_span():
    winners = psyq_detect.resolve_versions([
        psyq_detect.Slot(start=0, length=50, candidates=[_mk_entry(50)]),
        psyq_detect.Slot(start=100, length=45, candidates=[_mk_entry(45)]),
    ])
    assert psyq_detect.accepted_gaps(winners, 0, 145) == [(50, 100)]


def test_accepted_gaps_includes_small_gaps():
    # unlike a confident-match-only view, even a tiny gap must be reported -- no length floor
    # (psyq-r1-review.md finding 3: a short but real, accepted object must never be hidden inside
    # what looks like an "unmatched" gap, nor must a genuine short gap be dropped for being small).
    winners = psyq_detect.resolve_versions([
        psyq_detect.Slot(start=0, length=40, candidates=[_mk_entry(40)]),
        psyq_detect.Slot(start=45, length=40, candidates=[_mk_entry(40)]),
    ])
    assert psyq_detect.accepted_gaps(winners, 0, 85) == [(40, 45)]


def test_accepted_gaps_covered_plus_unmatched_equals_span():
    winners = psyq_detect.resolve_versions([
        psyq_detect.Slot(start=0, length=13, candidates=[_mk_entry(13)]),
        psyq_detect.Slot(start=20, length=7, candidates=[_mk_entry(7)]),
        psyq_detect.Slot(start=50, length=30, candidates=[_mk_entry(30)]),
    ])
    span = 90
    gaps = psyq_detect.accepted_gaps(winners, 0, span)
    covered = sum(w.slot.length for w in winners)
    unmatched = sum(e - s for s, e in gaps)
    assert covered + unmatched == span  # psyq-r1-review.md finding 3


# --- psyq_detect: SDK-version intersection inference ------------------------------------------------


def test_resolve_versions_records_full_candidate_version_set_per_slot():
    slot = psyq_detect.Slot(start=0, length=20, candidates=[
        _mk_entry(20, version="260", module="M.OBJ"), _mk_entry(20, version="370", module="M.OBJ"),
        _mk_entry(20, version="400", module="M.OBJ")])
    winners = psyq_detect.resolve_versions([slot])
    assert winners[0].version_set == frozenset({"260", "370", "400"})


def test_resolve_versions_single_candidate_slot_has_singleton_version_set():
    slot = psyq_detect.Slot(start=0, length=20, candidates=[_mk_entry(20)])
    winners = psyq_detect.resolve_versions([slot])
    assert winners[0].name_ambiguous is False
    assert winners[0].version_set == frozenset({"400"})  # _mk_entry's default version


def test_resolve_versions_flags_name_ambiguous_for_differently_named_candidates():
    slot = psyq_detect.Slot(start=0, length=20, candidates=[
        _mk_entry(20, name="Alpha", module="M.OBJ"), _mk_entry(20, name="Beta", module="M.OBJ")])
    winners = psyq_detect.resolve_versions([slot])
    assert len(winners) == 1
    assert winners[0].name_ambiguous is True


def test_resolve_library_versions_narrowed_by_one_distinguishing_object():
    # many slots are byte-identical across an old and a new SDK version (so each, alone, proves
    # nothing), but ONE object's bytes exist only in the new version -- that alone must resolve the
    # whole library to the new version, not get outvoted or averaged. This reproduces (synthetically)
    # psyq-r1-review.md finding 2's own LIBGTE.LIB example: many old/new-identical objects plus one
    # new-only object -> the library is definitively "new".
    ambiguous_slots = [
        psyq_detect.Slot(start=i * 20, length=20, candidates=[
            _mk_entry(20, version="260", module=f"M{i}.OBJ"),
            _mk_entry(20, version="400", module=f"M{i}.OBJ"),
        ])
        for i in range(5)
    ]
    distinguishing_slot = psyq_detect.Slot(start=100, length=20,
                                            candidates=[_mk_entry(20, version="400", module="NEWONLY.OBJ")])
    winners = psyq_detect.resolve_versions(ambiguous_slots + [distinguishing_slot])
    st = psyq_detect.resolve_library_versions(winners)["LIBFOO.LIB"]
    assert st.mixed is False
    assert st.resolved == frozenset({"400"})
    assert st.distinguishing == 1


def test_resolve_library_versions_unresolved_without_a_distinguishing_object():
    # every matched object is compatible with both versions and none narrows it -- must be reported
    # as unresolved (both versions still possible), not silently picked and never "mixed".
    slots = [
        psyq_detect.Slot(start=i * 20, length=20, candidates=[
            _mk_entry(20, version="370", module=f"M{i}.OBJ"),
            _mk_entry(20, version="400", module=f"M{i}.OBJ"),
        ])
        for i in range(3)
    ]
    winners = psyq_detect.resolve_versions(slots)
    st = psyq_detect.resolve_library_versions(winners)["LIBFOO.LIB"]
    assert st.mixed is False
    assert st.resolved == frozenset({"370", "400"})
    assert st.distinguishing == 0


def test_resolve_library_versions_mixed_when_evidence_is_incompatible():
    # object A's bytes exist ONLY in 260, object B's bytes exist ONLY in 400 -- no single SDK
    # version explains both, so this genuinely is a mixed build (psyq-r1-review.md finding 2: only
    # assert "mixed" when the evidence is actually incompatible, i.e. the intersection is empty).
    slot_a = psyq_detect.Slot(start=0, length=20, candidates=[_mk_entry(20, version="260", module="A.OBJ")])
    slot_b = psyq_detect.Slot(start=20, length=20, candidates=[_mk_entry(20, version="400", module="B.OBJ")])
    winners = psyq_detect.resolve_versions([slot_a, slot_b])
    st = psyq_detect.resolve_library_versions(winners)["LIBFOO.LIB"]
    assert st.mixed is True
    assert st.forced == frozenset({"260", "400"})


def test_resolve_library_versions_counts_objects_and_functions():
    slots = [
        psyq_detect.Slot(start=0, length=20, candidates=[_mk_entry(20, module="A.OBJ")]),
        psyq_detect.Slot(start=20, length=20, candidates=[_mk_entry(20, module="B.OBJ")]),
    ]
    winners = psyq_detect.resolve_versions(slots)
    st = psyq_detect.resolve_library_versions(winners)["LIBFOO.LIB"]
    assert st.objects == 2
    assert st.functions == 2  # _mk_entry gives each module exactly one labeled function


# --- psyq_detect: symbol-file rendering -------------------------------------------------------------


def test_resolve_versions_attribution_ambiguous_slot_resolves_to_the_library_its_own_evidence_supports():
    # the exact same bytes are a real, named object in two different libraries' signature snapshots
    # (psyq-r2-review.md finding 1's real LIBAPI.LIB/LIBCARD.LIB example, reproduced synthetically).
    # LIBCARD.LIB's other, unambiguous evidence is definitively 400 and agrees with this slot's
    # LIBCARD-attributed candidate; LIBAPI.LIB's other, unambiguous evidence is ALSO definitively
    # 400 but DISAGREES with this slot's LIBAPI-attributed candidate (260) -- so only the LIBCARD
    # attribution survives, and it must win: not a foreign-evidence "LIBAPI is 4.0.0" claim, and not
    # a false "LIBCARD is mixed" or "LIBAPI is mixed" claim from evidence that was never really that
    # library's own to begin with.
    libcard_other = psyq_detect.Slot(start=0, length=20, candidates=[
        _mk_entry(20, library="LIBCARD.LIB", module="OTHER.OBJ", version="400")])
    libapi_other = psyq_detect.Slot(start=20, length=20, candidates=[
        _mk_entry(20, library="LIBAPI.LIB", module="C099.OBJ", version="400")])
    ambiguous = psyq_detect.Slot(start=40, length=20, candidates=[
        _mk_entry(20, library="LIBCARD.LIB", module="CARD_INFO.OBJ", version="400"),
        _mk_entry(20, library="LIBAPI.LIB", module="C171.OBJ", version="260"),
    ])
    winners = psyq_detect.resolve_versions([libcard_other, libapi_other, ambiguous])
    w = next(w for w in winners if w.slot is ambiguous)
    assert w.attribution_ambiguous is True
    assert w.attribution_resolved is True
    assert (w.entry.library, w.entry.module) == ("LIBCARD.LIB", "CARD_INFO.OBJ")
    assert w.version_set == frozenset({"400"})

    stats = psyq_detect.resolve_library_versions(winners)
    assert stats["LIBCARD.LIB"].mixed is False
    assert stats["LIBCARD.LIB"].resolved == frozenset({"400"})
    assert stats["LIBCARD.LIB"].objects == 2  # OTHER.OBJ + CARD_INFO.OBJ; C171.OBJ correctly excluded
    assert stats["LIBAPI.LIB"].mixed is False
    assert stats["LIBAPI.LIB"].resolved == frozenset({"400"})  # unpolluted by the foreign 260 candidate
    assert stats["LIBAPI.LIB"].objects == 1  # only C099.OBJ -- the ambiguous slot contributes nothing


def test_resolve_versions_attribution_ambiguous_slot_left_unresolved_without_disambiguating_evidence():
    # neither candidate library has any other evidence to compare against -- the slot's true
    # attribution genuinely can't be determined from this EXE alone, and it must not be forced into
    # either library's stats (psyq-r2-review.md finding 1's explicit "don't jump to mixed"):
    # including it in both would risk manufacturing a false mixed-build verdict for whichever
    # library's other evidence happens to disagree with it.
    ambiguous = psyq_detect.Slot(start=0, length=20, candidates=[
        _mk_entry(20, library="LIBCARD.LIB", module="CARD_INFO.OBJ", version="400"),
        _mk_entry(20, library="LIBAPI.LIB", module="C171.OBJ", version="260"),
    ])
    winners = psyq_detect.resolve_versions([ambiguous])
    w = winners[0]
    assert w.attribution_ambiguous is True
    assert w.attribution_resolved is False
    assert w.version_set == frozenset()
    assert {(lib, mod) for lib, mod, _vset in w.attribution_alternatives} == {
        ("LIBAPI.LIB", "C171.OBJ"), ("LIBCARD.LIB", "CARD_INFO.OBJ")}

    stats = psyq_detect.resolve_library_versions(winners)
    assert stats == {}  # contributes to no library at all -- not "mixed", not counted anywhere


def _mk_labeled_entry(length, *, version, library="LIBFOO.LIB", module, labels):
    return psyq_sigs.SigEntry(version=version, library=library, module=module,
                               pattern=b"\x00" * length, runs=[(0, b"\x00" * length)], length=length,
                               labels=labels, anchor_offset=0, anchor=b"\x00" * min(length, psyq_sigs.ANCHOR_MAX))


def test_resolve_versions_picks_the_resolved_librarys_own_labels_not_an_alphabetical_pick():
    # psyq-r3-review.md's finding, reproduced synthetically: a slot's bytes are identical between an
    # old and new SDK snapshot, but the object was renamed between them (e.g. InitCARD -> InitCARD2,
    # the review's real example). Once the library's OTHER evidence definitively resolves it to the
    # new version, this slot's emitted name must come from that version's own label -- not whichever
    # version's first label name sorts alphabetically first, which here would wrongly pick the OLD
    # name ("InitCARD" < "InitCARD2").
    renamed_slot = psyq_detect.Slot(start=0, length=20, candidates=[
        _mk_entry(20, version="300", module="M.OBJ", name="InitCARD"),
        _mk_entry(20, version="400", module="M.OBJ", name="InitCARD2"),
    ])
    # forces LIBFOO.LIB to resolve definitively to 400: this object's bytes exist only in 400.
    new_only_slot = psyq_detect.Slot(start=100, length=20,
                                      candidates=[_mk_entry(20, version="400", module="NEWONLY.OBJ")])
    winners = psyq_detect.resolve_versions([renamed_slot, new_only_slot])
    st = psyq_detect.resolve_library_versions(winners)["LIBFOO.LIB"]
    assert st.resolved == frozenset({"400"})  # the library really did resolve to one version

    w = next(w for w in winners if w.slot is renamed_slot)
    assert w.entry.version == "400"
    assert [label.name for label in w.entry.labels] == ["InitCARD2"]
    assert w.version_ambiguous is False


def test_resolve_versions_final_entry_carries_the_resolved_versions_whole_label_table():
    # The bug wasn't limited to a slot's *first* label: the old code's sort key only ever looked at
    # `labels[0].name`, so a non-first label could come from the wrong version even when the first
    # happened to agree between versions. Here the first label's name is identical in both versions,
    # but the second (non-first) label was renamed.
    old_labels = [psyq_sigs.Label(name="Same", offset=0, size=8),
                  psyq_sigs.Label(name="OldSecond", offset=8, size=12)]
    new_labels = [psyq_sigs.Label(name="Same", offset=0, size=8),
                  psyq_sigs.Label(name="NewSecond", offset=8, size=12)]
    multi_slot = psyq_detect.Slot(start=0, length=20, candidates=[
        _mk_labeled_entry(20, version="300", module="M2.OBJ", labels=old_labels),
        _mk_labeled_entry(20, version="400", module="M2.OBJ", labels=new_labels),
    ])
    new_only_slot = psyq_detect.Slot(start=100, length=20,
                                      candidates=[_mk_entry(20, version="400", module="NEWONLY.OBJ")])
    winners = psyq_detect.resolve_versions([multi_slot, new_only_slot])
    st = psyq_detect.resolve_library_versions(winners)["LIBFOO.LIB"]
    assert st.resolved == frozenset({"400"})

    w = next(w for w in winners if w.slot is multi_slot)
    assert [label.name for label in w.entry.labels] == ["Same", "NewSecond"]


def test_resolve_versions_version_ambiguous_when_library_does_not_resolve_to_one_version():
    # no object in this synthetic library distinguishes 300 from 400 -- LIBFOO.LIB stays unresolved
    # (two compatible versions remain). The chosen entry must still be a deterministic pick (the
    # numerically lowest eligible version) and must be flagged `version_ambiguous` so docs/psyq.md
    # reports the alternative explicitly instead of silently presenting one pick as resolved.
    slot = psyq_detect.Slot(start=0, length=20, candidates=[
        _mk_entry(20, version="300", module="M.OBJ", name="Old"),
        _mk_entry(20, version="400", module="M.OBJ", name="New"),
    ])
    winners = psyq_detect.resolve_versions([slot])
    st = psyq_detect.resolve_library_versions(winners)["LIBFOO.LIB"]
    assert st.resolved == frozenset({"300", "400"})

    w = winners[0]
    assert w.version_ambiguous is True
    assert w.entry.version == "300"  # deterministic: numerically lowest eligible version
    assert w.entry.labels[0].name == "Old"


def test_audit_symbol_versions_flags_an_entry_outside_its_librarys_resolved_set():
    entry = _mk_entry(20, version="300", module="M.OBJ")
    slot = psyq_detect.Slot(start=0, length=20, candidates=[entry])
    exe = psyq_detect.ExeText(name="TEST.EXE", path=Path("unused"), t_addr=0x80010000, text=b"")
    winner = psyq_detect.Winner(slot=slot, entry=entry, name_ambiguous=False,
                                 version_set=frozenset({"300"}), attribution_ambiguous=False,
                                 attribution_resolved=True, attribution_alternatives=[])
    stats = {"LIBFOO.LIB": psyq_detect.LibraryVersion(resolved=frozenset({"400"}), mixed=False,
                                                        forced=frozenset(), distinguishing=1,
                                                        objects=1, functions=1)}
    result = psyq_detect.ExeMatchResult(exe=exe, library_start=exe.t_addr, library_end=exe.t_addr + 20,
                                         winners=[winner], rejected_overlaps=[], gaps=[],
                                         object_matched_bytes=20, library_stats=stats)
    assert psyq_detect.audit_symbol_versions(result) == 1


def test_audit_symbol_versions_zero_when_attribution_is_unresolved():
    # no library to check a name against yet -- reported separately (attribution ambiguities), not a
    # version-audit violation.
    entry = _mk_entry(20, version="400", module="M.OBJ")
    slot = psyq_detect.Slot(start=0, length=20, candidates=[entry])
    exe = psyq_detect.ExeText(name="TEST.EXE", path=Path("unused"), t_addr=0x80010000, text=b"")
    winner = psyq_detect.Winner(slot=slot, entry=entry, name_ambiguous=False,
                                 version_set=frozenset(), attribution_ambiguous=True,
                                 attribution_resolved=False, attribution_alternatives=[])
    result = psyq_detect.ExeMatchResult(exe=exe, library_start=exe.t_addr, library_end=exe.t_addr + 20,
                                         winners=[winner], rejected_overlaps=[], gaps=[],
                                         object_matched_bytes=20, library_stats={})
    assert psyq_detect.audit_symbol_versions(result) == 0


# --- psyq_detect: object-matched vs. function-named coverage accounting ----------------------------


def test_named_matched_bytes_and_unnamed_prefixes_for_a_leading_generated_label():
    # loc_0 at offset 0 is filtered by psyq_sigs._build_labels (r1 finding 4) -- the module's first
    # 8 bytes are correctly matched to a real object but covered by no function symbol at all; the
    # real label at a nonzero offset right after it still gets its own ordinary interval
    # (psyq-r2-review.md finding 4).
    raw_labels = [{"name": "loc_0", "offset": 0}, {"name": "RealFunc", "offset": 8}]
    labels = psyq_sigs._build_labels(raw_labels, length=24)
    entry = psyq_sigs.SigEntry(version="400", library="LIBFOO.LIB", module="MIXED.OBJ",
                                pattern=b"\x00" * 24, runs=[(0, b"\x00" * 24)], length=24,
                                labels=labels, anchor_offset=0, anchor=b"\x00" * 8)
    slot = psyq_detect.Slot(start=0, length=24, candidates=[entry])
    exe = psyq_detect.ExeText(name="TEST.EXE", path=Path("unused"), t_addr=0x80010000, text=b"")
    winner = psyq_detect.Winner(slot=slot, entry=entry, name_ambiguous=False,
                                 version_set=frozenset({"400"}), attribution_ambiguous=False,
                                 attribution_resolved=True, attribution_alternatives=[])
    result = psyq_detect.ExeMatchResult(exe=exe, library_start=exe.t_addr, library_end=exe.t_addr + 24,
                                         winners=[winner], rejected_overlaps=[], gaps=[],
                                         object_matched_bytes=24, library_stats={})

    prefixes = psyq_detect.unnamed_prefixes(result)
    assert prefixes == [(0x80010000, 8, "LIBFOO.LIB", "MIXED.OBJ")]
    assert psyq_detect.named_matched_bytes(result) == 16  # 24 object-matched - 8 unnamed leading bytes


def test_render_symbol_file_format():
    funcs = [psyq_detect.NamedFunction(name="PadInit", addr=0x80067FF8, size=0x18,
                                        library="LIBETC.LIB", module="PAD.OBJ", version="400")]
    text = psyq_detect.render_symbol_file(funcs)
    assert "PadInit = 0x80067ff8; // type:func size:0x18" in text
    assert text.startswith("//")  # header comments, in splat's comment syntax so handle_sym_addrs skips them


def test_render_symbol_file_disambiguates_reused_names_at_different_addresses():
    funcs = [
        psyq_detect.NamedFunction(name="Foo", addr=0x80010000, size=4, library="L", module="M", version="400"),
        psyq_detect.NamedFunction(name="Foo", addr=0x80010010, size=8, library="L", module="M", version="400"),
    ]
    text = psyq_detect.render_symbol_file(funcs)
    assert "Foo = 0x80010000; // type:func size:0x4" in text
    assert "Foo_80010010 = 0x80010010; // type:func size:0x8" in text


def test_render_symbol_file_drops_duplicate_address():
    funcs = [
        psyq_detect.NamedFunction(name="Foo", addr=0x80010000, size=4, library="L", module="M", version="400"),
        psyq_detect.NamedFunction(name="Bar", addr=0x80010000, size=4, library="L", module="M", version="400"),
    ]
    text = psyq_detect.render_symbol_file(funcs)
    assert "Foo = 0x80010000; // type:func size:0x4" in text
    assert "Bar" not in text  # same address already claimed by the first (sorted) entry


def test_render_symbol_file_loads_in_splats_real_parser(tmp_path):
    # Regression test for the `#` header lines that made splat's own parser (not just our
    # assumptions about its format) reject the file with "Line must contain a single semi-colon".
    # handle_sym_addrs needs no options/segment_manager global setup for a plain, segment-less,
    # rom-less symbol list like ours: check_valid_type short-circuits on type "func" (it's in
    # splat_sym_types) before touching disassembler_instance, and progress_bar/log need nothing
    # beyond the arguments given here.
    from splat.util import symbols as splat_symbols

    funcs = [
        psyq_detect.NamedFunction(name="PadInit", addr=0x80067FF8, size=0x18,
                                   library="LIBETC.LIB", module="PAD.OBJ", version="400"),
        psyq_detect.NamedFunction(name="GapFunc", addr=0x80068010, size=0x8,
                                   library="LIBETC.LIB", module="PAD.OBJ", version="400",
                                   evidence="positional", note="between PadInit and PadRead"),
    ]
    text = psyq_detect.render_symbol_file(funcs)
    path = tmp_path / "symbols.txt"
    path.write_text(text)

    splat_symbols.reset_symbols()
    splat_symbols.handle_sym_addrs(path, text.splitlines(), [])
    names = {sym.name for sym in splat_symbols.get_all_symbols()}
    assert names == {"PadInit", "GapFunc"}

    # Mutation check: put one header line back to `#` and confirm splat's parser now rejects it,
    # proving the test above would actually catch a regression back to the old format.
    mutated = text.replace(
        "// Psy-Q library symbols, matched from lab313ru/psx_psyq_signatures (docs/PLAN.md 1.4 item 2).",
        "# Psy-Q library symbols, matched from lab313ru/psx_psyq_signatures (docs/PLAN.md 1.4 item 2).",
        1,
    )
    assert mutated != text
    splat_symbols.reset_symbols()
    try:
        splat_symbols.handle_sym_addrs(path, mutated.splitlines(), [])
    except AssertionError as e:
        assert "single semi-colon" in str(e)
    else:
        raise AssertionError("expected handle_sym_addrs to reject a '#' header line")


# --- psyq_detect: call-target extraction ------------------------------------------------------------


def test_find_calls_direct_jal_and_j():
    base = 0x80010000
    code = code_of([encode_j(JAL_OP, 0x80012340), encode_j(J_OP, 0x80099998)])
    calls = psyq_detect.find_calls(code, base)
    assert calls == [
        psyq_detect.Call(caller=base, target=0x80012340, kind="jal"),
        psyq_detect.Call(caller=base + 4, target=0x80099998, kind="j"),
    ]


def test_find_calls_jalr_indirect_via_lui_addiu():
    base = 0x80010000
    code = code_of([
        encode_i(LUI_OP, 0, T0, 0x8006),      # lui $t0, 0x8006
        encode_i(ADDIU_OP, T0, T0, 0x1234),   # addiu $t0, $t0, 0x1234
        encode_jalr(T0),                       # jalr $t0
    ])
    calls = psyq_detect.find_calls(code, base)
    assert calls == [psyq_detect.Call(caller=base + 8, target=0x80061234, kind="jalr_indirect")]


def test_find_calls_jalr_indirect_via_lui_ori():
    base = 0x80010000
    code = code_of([
        encode_i(LUI_OP, 0, T1, 0x8007),      # lui $t1, 0x8007
        encode_i(ORI_OP, T1, T1, 0x4321),     # ori $t1, $t1, 0x4321
        encode_jalr(T1),                       # jalr $t1
    ])
    calls = psyq_detect.find_calls(code, base)
    assert calls == [psyq_detect.Call(caller=base + 8, target=0x80074321, kind="jalr_indirect")]


def test_find_calls_stale_constant_dropped_on_clobber():
    base = 0x80010000
    code = code_of([
        encode_i(LUI_OP, 0, T0, 0x8006),
        encode_i(ADDIU_OP, T0, T0, 0x1234),
        encode_i(LW_OP, SP, T0, 0),    # lw $t0, 0($sp) -- overwrites $t0 with an unknown runtime value
        encode_jalr(T0),
    ])
    assert psyq_detect.find_calls(code, base) == []  # $t0 is no longer a tracked constant


def test_find_calls_jalr_via_gp_excluded():
    # $gp is always live with the module's data-segment base; a jalr through it is never a genuine
    # computed function-pointer call in this codebase's idiom, so it must not be reported.
    base = 0x80010000
    code = code_of([
        encode_i(LUI_OP, 0, GP, 0x8009),
        encode_i(ADDIU_OP, GP, GP, 0x1234),
        encode_jalr(GP),
    ])
    assert psyq_detect.find_calls(code, base) == []


def test_find_calls_plain_jr_without_link_is_not_a_call():
    # jr $ra (opcode 0, funct 0x08, no rd/link) is a return, not a call -- must not be reported.
    base = 0x80010000
    jr_ra = (RA << 21) | 0x08
    code = code_of([jr_ra])
    assert psyq_detect.find_calls(code, base) == []


def test_find_calls_addiu_tracks_into_a_different_destination_register():
    # lui $t1,hi ; addiu $t0,$t1,lo -- the constant flows from $t1 into a DIFFERENT register $t0,
    # not just the self-referential addiu $t0,$t0,lo case (psyq-r1-review.md finding 5).
    base = 0x80010000
    code = code_of([
        encode_i(LUI_OP, 0, T1, 0x8006),     # lui $t1, 0x8006
        encode_i(ADDIU_OP, T1, T0, 0x1234),  # addiu $t0, $t1, 0x1234
        encode_jalr(T0),                      # jalr $t0
    ])
    calls = psyq_detect.find_calls(code, base)
    assert calls == [psyq_detect.Call(caller=base + 8, target=0x80061234, kind="jalr_indirect")]


def test_find_calls_jr_indirect_resolved_tail_call():
    # a resolved jr through anything but $ra is a tail call (jump to a computed target), not a
    # return -- must be reported, distinctly from jalr_indirect (psyq-r1-review.md finding 5).
    base = 0x80010000
    code = code_of([
        encode_i(LUI_OP, 0, T0, 0x8006),
        encode_i(ADDIU_OP, T0, T0, 0x1234),
        encode_jr(T0),
    ])
    calls = psyq_detect.find_calls(code, base)
    assert calls == [psyq_detect.Call(caller=base + 8, target=0x80061234, kind="jr_indirect")]


def test_find_calls_jr_via_gp_excluded():
    base = 0x80010000
    code = code_of([
        encode_i(LUI_OP, 0, GP, 0x8009),
        encode_i(ADDIU_OP, GP, GP, 0x1234),
        encode_jr(GP),
    ])
    assert psyq_detect.find_calls(code, base) == []


def test_find_calls_addiu_with_untracked_source_drops_destination():
    base = 0x80010000
    code = code_of([
        encode_i(ADDIU_OP, T1, T0, 0x1234),  # $t1 was never set -- $t0 must not become "known"
        encode_jalr(T0),
    ])
    assert psyq_detect.find_calls(code, base) == []


def test_find_calls_constant_does_not_survive_a_call_boundary():
    # a temporary register constant set before a jal must not still be trusted for a jalr after it
    # returns -- reproduces the false-indirect-call case from psyq-r1-review.md finding 5.
    base = 0x80010000
    code = code_of([
        encode_i(LUI_OP, 0, T0, 0x8006),      # lui $t0, 0x8006
        encode_i(ADDIU_OP, T0, T0, 0x1234),   # addiu $t0, $t0, 0x1234 -- $t0 now "known"
        encode_j(JAL_OP, 0x80050000),          # jal 0x80050000 -- a call boundary
        0,                                      # delay slot: nop
        encode_jalr(T0),                        # jalr $t0 -- must NOT resolve: $t0 is stale
    ])
    calls = psyq_detect.find_calls(code, base)
    assert calls == [psyq_detect.Call(caller=base + 8, target=0x80050000, kind="jal")]


def test_find_calls_constant_does_not_survive_a_return_boundary():
    # likewise across a jr $ra (return) boundary -- an old temporary constant from the function
    # that just returned must not leak into what looks like the start of the next one.
    base = 0x80010000
    code = code_of([
        encode_i(LUI_OP, 0, T0, 0x8006),
        encode_i(ADDIU_OP, T0, T0, 0x1234),
        encode_jr(RA),      # jr $ra -- a return boundary
        0,                    # delay slot: nop
        encode_jalr(T0),      # jalr $t0 -- must NOT resolve: $t0 is stale from before the return
    ])
    assert psyq_detect.find_calls(code, base) == []


def test_find_calls_constant_does_not_survive_a_call_boundary_via_a_defining_delay_slot():
    # r1's fix only cleared tracked state AT the transfer instruction itself, which let a
    # NON-NOP delay slot repopulate `known` right after -- the existing call-boundary test only
    # used a nop delay slot and missed this regression (psyq-r2-review.md finding 3). The delay
    # slot's own `lui` here legitimately executes and is used for its own (non-)call-detection, but
    # nothing it defines may survive past the call: the callee may clobber it.
    base = 0x80010000
    code = code_of([
        encode_i(LUI_OP, 0, T0, 0x8006),
        encode_i(ADDIU_OP, T0, T0, 0x1234),   # $t0 known, pre-call
        encode_j(JAL_OP, 0x80050000),          # jal 0x80050000 -- a call boundary
        encode_i(LUI_OP, 0, T0, 0x8009),        # delay slot: DEFINES $t0 to a new value (not a nop)
        encode_jalr(T0),                         # must NOT resolve: delay-slot $t0 doesn't survive the call
    ])
    calls = psyq_detect.find_calls(code, base)
    assert calls == [psyq_detect.Call(caller=base + 8, target=0x80050000, kind="jal")]


def test_find_calls_constant_does_not_survive_a_return_boundary_via_a_defining_delay_slot():
    # likewise for a return: the existing return-boundary test only used a nop delay slot
    # (psyq-r2-review.md finding 3).
    base = 0x80010000
    code = code_of([
        encode_jr(RA),                            # jr $ra -- a return boundary
        encode_i(LUI_OP, 0, T0, 0x8006),           # delay slot: DEFINES $t0 (not a nop)
        encode_jalr(T0),                            # must NOT resolve: belongs to whatever comes next
    ])
    assert psyq_detect.find_calls(code, base) == []


# --- psyq_detect: conditional branches (joins) -------------------------------------------------


def test_find_calls_branch_over_definition_not_resolved_at_the_join():
    # a branch skips straight past a lui/addiu that would otherwise establish $t0, landing directly
    # on the jalr -- a linear byte-order scan sees the lui/addiu immediately before the jalr and
    # would incorrectly resolve it if it didn't know the branch's target is a join that not every
    # path reaches with that definition in place (psyq-r2-review.md finding 2).
    base = 0x80010000
    code = code_of([
        encode_i(BEQ_OP, A0, ZERO, 3),          # beq $a0, $zero, +3 words -> lands on the jalr below
        0,                                        # delay slot: nop
        encode_i(LUI_OP, 0, T0, 0x8006),          # skipped on the taken path
        encode_i(ADDIU_OP, T0, T0, 0x1234),       # skipped on the taken path
        encode_jalr(T0),                           # branch target (a join): must NOT resolve
    ])
    assert psyq_detect.find_calls(code, base) == []


def test_find_calls_branch_join_clears_but_tracking_resumes_after_it():
    # the branch target above is a join and state is cleared on reaching it, but that must be a
    # one-time reset, not a permanent kill switch -- a fresh constant established right after the
    # join must still resolve normally (psyq-r2-review.md finding 2).
    base = 0x80010000
    code = code_of([
        encode_i(BEQ_OP, A0, ZERO, 3),          # beq $a0, $zero, +3 words -> lands 4 instructions down
        0,                                        # delay slot: nop
        encode_i(LUI_OP, 0, T0, 0x8006),          # skipped on the taken path (irrelevant here)
        encode_i(ADDIU_OP, T0, T0, 0x1234),       # skipped on the taken path (irrelevant here)
        # branch target (a join), where tracking resumes fresh:
        encode_i(LUI_OP, 0, T1, 0x8007),          # lui $t1, 0x8007
        encode_i(ADDIU_OP, T1, T1, 0x4321),       # addiu $t1, $t1, 0x4321
        encode_jalr(T1),                            # must resolve normally
    ])
    calls = psyq_detect.find_calls(code, base)
    assert calls == [psyq_detect.Call(caller=base + 24, target=0x80074321, kind="jalr_indirect")]


# --- psyq_detect: find_resolved_loads (memory-operand base-register resolution) -----------------


def test_find_resolved_loads_via_lui_addiu():
    base = 0x80010000
    code = code_of([
        encode_i(LUI_OP, 0, T0, 0x800B),       # lui $t0, 0x800b
        encode_i(ADDIU_OP, T0, T0, 0x51B0),    # addiu $t0, $t0, 0x51b0 -> $t0 = 0x800b51b0
        encode_i(LW_OP, T0, T1, 4),             # lw $t1, 4($t0)
    ])
    hits = psyq_detect.find_resolved_loads(code, base)
    assert hits == [(base + 8, 0x800B51B4)]


def test_find_resolved_loads_via_lui_ori():
    base = 0x80010000
    code = code_of([
        encode_i(LUI_OP, 0, T0, 0x800C),
        encode_i(ORI_OP, T0, T0, 0x1B10),      # ori $t0, $t0, 0x1b10 -> $t0 = 0x800c1b10
        encode_i(LW_OP, T0, T1, 0),
    ])
    hits = psyq_detect.find_resolved_loads(code, base)
    assert hits == [(base + 8, 0x800C1B10)]


def test_find_resolved_loads_gp_relative_excluded():
    # a gp-relative load's base is $gp, not a resolved absolute constant this function tracked
    # itself -- excluding it isn't optional: $gp is never assigned by lui/addiu in this stream, so
    # the exclusion only matters if some other test data ever primed $gp, which none of these do;
    # kept explicit so a future change to the gp handling doesn't silently start reporting these.
    base = 0x80010000
    code = code_of([encode_i(LW_OP, GP, T1, 0x10)])
    assert psyq_detect.find_resolved_loads(code, base) == []


def test_find_resolved_loads_stale_constant_dropped_on_clobber():
    base = 0x80010000
    code = code_of([
        encode_i(LUI_OP, 0, T0, 0x800B),
        encode_i(ADDIU_OP, T0, T0, 0x51B0),
        encode_i(LW_OP, ZERO, T0, 0),           # clobbers $t0 with an untracked load result
        encode_i(LW_OP, T0, T1, 0),             # $t0 is no longer a known constant
    ])
    assert psyq_detect.find_resolved_loads(code, base) == []


def test_find_resolved_loads_address_math_reports_completed_constants():
    base = 0x80010000
    code = code_of([
        encode_i(LUI_OP, 0, T0, 0x8009),
        encode_i(ADDIU_OP, T0, T0, 0x039C),    # $t0 = 0x8009039c: a table base, no load yet
    ])
    assert psyq_detect.find_resolved_loads(code, base) == []
    assert psyq_detect.find_resolved_loads(code, base, address_math=True) == [(base + 4, 0x8009039C)]


# --- psyq_detect: relocation-tolerant word comparison (psyq-cov-r1-review.md finding 7) ----------


ANDI_OP, SW_OP = 0x0C, 0x2B
T2, T3, V0 = 10, 11, 2


def encode_r(rs: int, rt: int, rd: int, funct: int = 0x21) -> int:
    return (rs << 21) | (rt << 16) | (rd << 11) | funct  # SPECIAL; default funct = addu


def test_compare_word_relocatable_fields_are_reloc():
    cw = psyq_detect.compare_word
    assert cw(encode_j(JAL_OP, 0x80012340), encode_j(JAL_OP, 0x80099998)) == psyq_detect.RELOC
    assert cw(encode_i(LUI_OP, 0, T0, 0x800B), encode_i(LUI_OP, 0, T0, 0x800C)) == psyq_detect.RELOC
    assert cw(encode_i(LW_OP, T0, T1, 4), encode_i(LW_OP, T0, T1, 0x5B0)) == psyq_detect.RELOC


def test_compare_word_addiu_immediate_is_imm_not_reloc():
    # it may be a %lo relocation, but just as often a constant: counted separately, as weaker evidence
    assert psyq_detect.compare_word(encode_i(ADDIU_OP, T0, T0, 1),
                                    encode_i(ADDIU_OP, T0, T0, 2)) == psyq_detect.IMM


def test_compare_word_register_mismatch_is_diff():
    cw = psyq_detect.compare_word
    assert cw(encode_i(ADDIU_OP, T0, T0, 1), encode_i(ADDIU_OP, T0, T1, 2)) == psyq_detect.DIFF
    assert cw(encode_i(LW_OP, T0, T1, 4), encode_i(LW_OP, T1, T1, 4)) == psyq_detect.DIFF
    assert cw(encode_i(LUI_OP, 0, T0, 0x800B), encode_i(LUI_OP, 0, T1, 0x800B)) == psyq_detect.DIFF


def test_compare_word_andi_and_branch_differences_are_diff():
    cw = psyq_detect.compare_word
    assert cw(encode_i(ANDI_OP, T0, T0, 0xFF), encode_i(ANDI_OP, T0, T0, 0x7F)) == psyq_detect.DIFF
    assert cw(encode_i(BEQ_OP, A0, ZERO, 3), encode_i(BEQ_OP, A0, ZERO, 5)) == psyq_detect.DIFF


def test_compare_word_wildcarded_bytes_compare_equal():
    # a signature's `??` bytes (mask 0) match anything, as in psyq_sigs.scan
    want = encode_j(JAL_OP, 0x80012340) & 0xFC000000
    assert psyq_detect.compare_word(encode_j(JAL_OP, 0x80099998), want, 0xFF000000) == psyq_detect.EQ


def test_relocation_compatible_tolerates_relocations_only():
    a = code_of([encode_j(JAL_OP, 0x80012340), encode_i(ADDIU_OP, SP, SP, -8 & 0xFFFF)])
    b = code_of([encode_j(JAL_OP, 0x80099998), encode_i(ADDIU_OP, SP, SP, -8 & 0xFFFF)])
    assert psyq_detect.relocation_compatible(a, b) is True
    assert psyq_detect.relocation_compatible(a, a) is True


def test_relocation_compatible_false_on_register_mismatch():
    a = code_of([encode_i(ADDIU_OP, T0, T0, 8)])
    b = code_of([encode_i(ADDIU_OP, T0, T1, 8)])
    assert psyq_detect.relocation_compatible(a, b) is False


def test_relocation_compatible_false_on_andi_difference():
    a = code_of([encode_i(ANDI_OP, T0, T0, 0xFF)])
    b = code_of([encode_i(ANDI_OP, T0, T0, 0x7F)])
    assert psyq_detect.relocation_compatible(a, b) is False


def test_relocation_compatible_false_for_length_mismatch():
    a = code_of([encode_i(ADDIU_OP, SP, SP, -8 & 0xFFFF)])
    assert psyq_detect.relocation_compatible(a, a + a) is False


def test_compare_code_counts_reloc_and_imm_separately():
    a = code_of([encode_j(JAL_OP, 0x80012340), encode_i(ADDIU_OP, T0, T0, 1), encode_r(T0, T1, T2),
                 encode_i(ANDI_OP, T0, T0, 1)])
    b = code_of([encode_j(JAL_OP, 0x80099998), encode_i(ADDIU_OP, T0, T0, 2), encode_r(T0, T1, T2),
                 encode_i(ANDI_OP, T0, T0, 2)])
    c = psyq_detect.compare_code(a, b)
    assert (c.words, c.eq, c.reloc, c.imm, c.diff) == (4, 1, 1, 1, 1)
    assert c.similarity == 0.75


# --- psyq_detect: sliding search and claim selection (psyq-cov-r1-review.md finding 1) ----------


def _distinct_words(n: int, salt: int = 0) -> list:
    """n R-type words, no two alike (no field a relocation could touch)."""
    return [encode_r((k + salt) % 32, (3 * k + 1) % 32, (5 * k + 2 + salt) % 32) for k in range(n)]


def _mk_code_entry(words: list, labels: list, *, version="400", library="LIBFOO.LIB", module="FOO.OBJ"):
    pattern = code_of(words)
    return psyq_sigs.SigEntry(version=version, library=library, module=module, pattern=pattern,
                               runs=[(0, pattern)], length=len(pattern), labels=labels,
                               anchor_offset=0, anchor=pattern[: psyq_sigs.ANCHOR_MAX])


def test_slide_search_finds_a_different_build_of_a_whole_object():
    obj = _distinct_words(20)
    labels = [psyq_sigs.Label(name="First", offset=0, size=48), psyq_sigs.Label(name="Second", offset=48, size=32)]
    entry = _mk_code_entry(obj, labels)
    built = list(obj)
    built[5] = encode_r(1, 2, 3, funct=0x23)  # one word of "First" differs: a different build
    t_addr = 0x80010000
    text = code_of(_distinct_words(8, salt=7) + built + _distinct_words(8, salt=9))
    gap = (t_addr + 32, t_addr + 32 + 80)
    res = psyq_detect.slide_search(text, t_addr, [gap], [entry])
    claims = psyq_detect.select_claims(res.claims, [gap], {})
    by_name = {c.name: c for c in claims}
    assert set(by_name) == {"First", "Second"}
    assert by_name["First"].addr == gap[0] and by_name["First"].function.diff == 1
    assert by_name["Second"].function.diff == 0
    assert by_name["Second"].object_similarity == 19 / 20
    assert by_name["First"].named  # 11/12 of a 48-byte function
    assert by_name["Second"].named  # only 32 bytes, but its whole object aligns at 95%


def test_slide_search_names_one_exact_function_when_its_object_differs():
    first = _distinct_words(12)
    second = _distinct_words(12, salt=3)
    labels = [psyq_sigs.Label(name="Same", offset=0, size=48), psyq_sigs.Label(name="Other", offset=48, size=48)]
    entry = _mk_code_entry(first + second, labels)
    t_addr = 0x80010000
    text = code_of(first + _distinct_words(12, salt=11))  # the object's second half is different code
    gap = (t_addr, t_addr + len(text))
    res = psyq_detect.slide_search(text, t_addr, [gap], [entry])
    claims = psyq_detect.select_claims(res.claims, [gap], {})
    assert [(c.name, c.addr, c.named) for c in claims] == [("Same", t_addr, True)]
    assert claims[0].object_similarity is None  # the object is far below the class (b) threshold


def test_slide_search_places_an_object_that_runs_over_the_gap_edge():
    # the object starts 16 bytes before the gap, inside a strict match: the part in the gap is a
    # class (b) claim, clipped to the gap and therefore never named
    obj = _distinct_words(16)
    entry = _mk_code_entry(obj, [psyq_sigs.Label(name="Edge", offset=0, size=64)])
    t_addr = 0x80010000
    text = code_of(obj)
    gap = (t_addr + 16, t_addr + 64)
    res = psyq_detect.slide_search(text, t_addr, [gap], [entry])
    claims = psyq_detect.select_claims(res.claims, [gap], {})
    assert len(claims) == 1
    assert (claims[0].addr, claims[0].size, claims[0].clipped, claims[0].named) == (gap[0], 48, True, False)


def test_select_claims_prefers_the_alignment_its_neighbours_agree_with():
    # two byte-identical functions (a left/right pair) in one object: each label matches both places
    # on its own; only the alignment where both line up is right
    pair = _distinct_words(12)
    head = _distinct_words(12, salt=5)
    labels = [psyq_sigs.Label(name="Head", offset=0, size=48), psyq_sigs.Label(name="Left", offset=48, size=48),
              psyq_sigs.Label(name="Right", offset=96, size=48)]
    entry = _mk_code_entry(head + pair + pair, labels)
    t_addr = 0x80010000
    text = code_of(head + pair + pair)
    gap = (t_addr, t_addr + len(text))
    res = psyq_detect.slide_search(text, t_addr, [gap], [entry])
    claims = psyq_detect.select_claims(res.claims, [gap], {})
    assert [(c.name, c.addr - t_addr) for c in claims if c.named] == [("Head", 0), ("Left", 48), ("Right", 96)]


def test_select_claims_leaves_an_ambiguous_name_unnamed():
    # the same bytes are a whole single-function object under two different names: a guess, not a name
    code = _distinct_words(12)
    e1 = _mk_code_entry(code, [psyq_sigs.Label(name="Pause", offset=0, size=48)], module="PAUSE.OBJ")
    e2 = _mk_code_entry(code, [psyq_sigs.Label(name="Stop", offset=0, size=48)], module="STOP.OBJ")
    t_addr = 0x80010000
    text = code_of(code)
    gap = (t_addr, t_addr + len(text))
    res = psyq_detect.slide_search(text, t_addr, [gap], [e1, e2])
    claims = psyq_detect.select_claims(res.claims, [gap], {})
    assert len(claims) == 1
    assert not claims[0].named
    assert {claims[0].name, *claims[0].alt_names} == {"Pause", "Stop"}


def test_slide_search_reports_the_best_tracked_library_alignment_even_below_threshold():
    obj = _distinct_words(10)
    entry = _mk_code_entry(obj, [psyq_sigs.Label(name="GsFoo", offset=0, size=40)], library="LIBGS.LIB")
    built = obj[:5] + _distinct_words(5, salt=13)
    t_addr = 0x80010000
    text = code_of(built)
    res = psyq_detect.slide_search(text, t_addr, [(t_addr, t_addr + len(text))], [entry])
    assert res.claims == []
    sim, at, e = res.best_by_library["LIBGS.LIB"]
    assert (sim, at, e) == (0.5, t_addr, entry)


# --- psyq_detect: splitting gaps into functions (psyq-cov-r1-review.md findings 1 and 2) -----------


NOP = 0
JR_RA = encode_jr(RA)


def test_split_functions_cuts_after_returns_entry_points_and_padding():
    base = 0x80020000
    words = [
        encode_i(BEQ_OP, A0, ZERO, 3),   # 0x00: early-return branch over the first jr $ra, to 0x10
        NOP,
        JR_RA, NOP,                      # 0x08: not a function end: the branch above jumps past it
        encode_r(T0, T1, T2),            # 0x10
        JR_RA, NOP,                      # 0x14: end of the first function
        NOP, NOP,                        # 0x1c: padding
        encode_r(T0, T1, T3),            # 0x24: second function
        encode_r(T0, T1, T2),            # 0x28: an entry point (a call target) inside it
        JR_RA, NOP,                      # 0x2c
    ]
    pieces = psyq_detect.split_functions(code_of(words), base, {base + 0x28})
    assert pieces == [(base, base + 0x1c), (base + 0x1c, base + 0x24), (base + 0x24, base + 0x28),
                      (base + 0x28, base + 0x34)]


def test_falls_through():
    base = 0x80020000
    assert psyq_detect.falls_through(code_of([encode_r(T0, T1, T2), JR_RA, NOP]), base) is False
    assert psyq_detect.falls_through(code_of([encode_r(T0, T1, T2), encode_r(T0, T1, T3)]), base) is True
    assert psyq_detect.falls_through(code_of([encode_r(T0, T1, T2), NOP, NOP]), base) is False


def test_pointer_table_finds_a_stride_8_table_from_a_base_one_word_early():
    t_addr = 0x80010000
    targets = {0x80010100, 0x80010140, 0x80010180}
    data = [0xAAAA, 0x80010100, 0xBBBB, 0x80010140, 0xCCCC, 0x80010180, 0xDDDD, 0x12345678]
    exe = psyq_detect.ExeText(name="T.EXE", path=Path("unused"), t_addr=t_addr, text=code_of(data))
    assert psyq_detect.pointer_table(exe, t_addr, targets) == (t_addr + 4, 8, [0x80010100, 0x80010140, 0x80010180])
    assert psyq_detect.pointer_table(exe, t_addr + 0x1c, targets) is None


# --- psyq_detect: per-function classification --------------------------------------------------------


def _gf(start, size, **kw):
    return psyq_detect.GapFunction(start=start, end=start + size, **kw)


def test_classify_functions_decisive_then_call_graph_then_link_order():
    lib = [(0x1000, 0x1100), (0x1400, 0x1500)]
    f_game = _gf(0x1100, 0x40, calls_overlay=[(0x1104, 0x80101000)])
    f_helper = _gf(0x1140, 0x40, gap_callers=[(0x1108, 0x1100)])   # only the game code next to it calls it
    f_pad = _gf(0x1180, 0x10, cls="d")
    f_lib = _gf(0x1190, 0x70, lib_callers=[0x1010])
    f_loose = _gf(0x1200, 0x200)                                   # no caller: link order decides
    fs = [f_game, f_helper, f_pad, f_lib, f_loose]
    psyq_detect.classify_functions(fs, lib)
    assert [f.cls for f in fs] == ["c", "c", "d", "a", "a"]


def test_classify_functions_unknown_next_to_game_code():
    lib = [(0x1000, 0x1100)]
    f_loose = _gf(0x1100, 0x40)
    f_game = _gf(0x1140, 0x40, calls_game=[(0x1144, 0x80010000)])
    fs = [f_loose, f_game]
    psyq_detect.classify_functions(fs, lib)
    assert [f.cls for f in fs] == ["?", "c"]


def test_classify_functions_game_calls_alone_do_not_make_game_code():
    # game code calls library functions all the time: a game-unit caller is not evidence either way
    lib = [(0x1000, 0x1100), (0x1140, 0x1200)]
    f = _gf(0x1100, 0x40, game_callers=[("main", 0x80012000)])
    psyq_detect.classify_functions([f], lib)
    assert f.cls == "a"


# --- psyq_detect: analyze_gaps end to end (per-EXE facts, short-match drops) ----------------------


def _winner_at(start: int, words: list, name: str):
    entry = _mk_code_entry(words, [psyq_sigs.Label(name=name, offset=0, size=4 * len(words))], module=name + ".OBJ")
    slot = psyq_detect.Slot(start=start, length=entry.length, candidates=[entry])
    return psyq_detect.Winner(slot=slot, entry=entry, name_ambiguous=False, version_set=frozenset({"400"}),
                              attribution_ambiguous=False, attribution_resolved=True, attribution_alternatives=[])


def _synthetic_result(gap_words: list):
    """strict match (40 bytes) | gap | short strict match (16 bytes) | strict match (40 bytes)."""
    t_addr = 0x80067ff8
    w1_words = _distinct_words(9) + [JR_RA]
    short_words = [encode_r(T0, T1, T2), encode_r(T1, T2, T3), JR_RA, NOP]
    w3_words = _distinct_words(9, salt=4) + [JR_RA]
    words = w1_words + gap_words + short_words + w3_words
    exe = psyq_detect.ExeText(name="T.EXE", path=Path("unused"), t_addr=t_addr, text=code_of(words))
    g0 = 4 * len(w1_words)
    s0 = g0 + 4 * len(gap_words)
    winners = [_winner_at(0, w1_words, "LibA"), _winner_at(s0, short_words, "Tiny"),
               _winner_at(s0 + 16, w3_words, "LibB")]
    return psyq_detect.ExeMatchResult(
        exe=exe, library_start=t_addr, library_end=t_addr + len(exe.text), winners=winners,
        rejected_overlaps=[], gaps=[(t_addr + g0, t_addr + s0)],
        object_matched_bytes=sum(w.slot.length for w in winners),
        library_stats=psyq_detect.resolve_library_versions(winners))


def test_analyze_gaps_overlay_evidence_is_a_rock_neo_fact_only():
    gap_words = [encode_r(T0, T1, T2), encode_j(JAL_OP, 0x80101D94), NOP, JR_RA, NOP]
    result = _synthetic_result(gap_words)
    main = psyq_detect.analyze_gaps(result, "main", {}, set(), [])
    logo = psyq_detect.analyze_gaps(result, "logo", {}, set(), [])
    assert [f.cls for f in main.functions] == ["c"]
    assert [f.cls for f in logo.functions] == ["a"]  # LOGO has no overlays: no game-code evidence
    assert main.game_code_bytes == 20 and logo.game_code_bytes == 0
    assert main.library_code_bytes == len(result.exe.text) - 20


def test_analyze_gaps_game_global_touch_is_a_rock_neo_fact_only():
    gap_words = [encode_i(LUI_OP, 0, T0, 0x800B), encode_i(ADDIU_OP, T0, T0, 0x51B0),
                 encode_i(SW_OP, T0, T1, 4), JR_RA, NOP]
    result = _synthetic_result(gap_words)
    assert [f.cls for f in psyq_detect.analyze_gaps(result, "main", {}, set(), []).functions] == ["c"]
    assert [f.cls for f in psyq_detect.analyze_gaps(result, "logo", {}, set(), []).functions] == ["a"]
    assert psyq_detect.EXE_FACTS["logo"] == psyq_detect.ExeFacts(game_globals={}, overlay_floor=None)


def test_analyze_gaps_drops_a_short_match_the_gap_code_runs_into():
    gap_words = [encode_r(T0, T1, T2), encode_r(T0, T1, T3)]  # no return: it runs into "Tiny"
    result = _synthetic_result(gap_words)
    an = psyq_detect.analyze_gaps(result, "main", {}, set(), [])
    assert [w.entry.labels[0].name for w, _why in an.dropped] == ["Tiny"]
    assert [f.name for f in an.named] == ["LibA", "LibB"]
    assert an.result.gaps == [(result.gaps[0][0], result.gaps[0][1] + 16)]


def test_analyze_gaps_keeps_a_short_match_after_a_return():
    gap_words = [encode_r(T0, T1, T2), JR_RA, NOP]
    an = psyq_detect.analyze_gaps(_synthetic_result(gap_words), "main", {}, set(), [])
    assert an.dropped == []
    assert [f.name for f in an.named] == ["LibA", "Tiny", "LibB"]


def test_game_code_ranges_bridge_padding_between_game_functions():
    an = psyq_detect.GapAnalysis(result=None, functions=[
        _gf(0x100, 0x10, cls="c"), _gf(0x110, 0x8, cls="d"), _gf(0x118, 0x10, cls="c"),
        _gf(0x128, 0x10, cls="a"), _gf(0x138, 0x10, cls="c")], claims=[], slide=None, dropped=[], named=[])
    assert an.game_code_ranges() == [(0x100, 0x128), (0x138, 0x148)]


def test_check_exeinfo_game_code_reports_drift(monkeypatch):
    an = psyq_detect.GapAnalysis(result=None, functions=[_gf(0x100, 0x10, cls="c")], claims=[],
                                 slide=None, dropped=[], named=[])
    monkeypatch.setitem(psyq_detect.exeinfo.EXPECTED["ROCK_NEO.EXE"], "embedded_game_code", [(0x100, 0x110)])
    assert psyq_detect.check_exeinfo_game_code(an) == []
    monkeypatch.setitem(psyq_detect.exeinfo.EXPECTED["ROCK_NEO.EXE"], "embedded_game_code", [(0x100, 0x120)])
    assert len(psyq_detect.check_exeinfo_game_code(an)) == 1


def test_pair_across_exes_matches_same_size_relocation_compatible_functions():
    main_code = code_of([encode_j(JAL_OP, 0x80012340), encode_i(ADDIU_OP, SP, SP, -8 & 0xFFFF)])
    logo_code = code_of([encode_j(JAL_OP, 0x8001D000), encode_i(ADDIU_OP, SP, SP, -8 & 0xFFFF)])

    def analysis(name, t_addr, code):
        exe = psyq_detect.ExeText(name=name, path=Path("unused"), t_addr=t_addr, text=code)
        result = psyq_detect.ExeMatchResult(exe=exe, library_start=t_addr, library_end=t_addr + len(code),
                                            winners=[], rejected_overlaps=[], gaps=[], object_matched_bytes=0,
                                            library_stats={})
        return psyq_detect.GapAnalysis(result=result, functions=[_gf(t_addr, len(code), cls="a")], claims=[],
                                       slide=None, dropped=[], named=[])

    a = analysis("MAIN.EXE", 0x80067FF8, main_code)
    b = analysis("LOGO.EXE", 0x80012624, logo_code)
    psyq_detect.pair_across_exes(a, b)
    assert a.functions[0].cross[:2] == (0x80012624, 0x80012624 + 8)
    assert a.functions[0].cross[2].reloc == 1
    assert b.functions[0].cross[:2] == (0x80067FF8, 0x80067FF8 + 8)


# --- psyq_detect: library_call_sites -------------------------------------------------------------


def test_library_call_sites_lists_each_call_site_inside_the_envelope_by_unit():
    exe = psyq_detect.ExeText(name="TEST.EXE", path=Path("unused"), t_addr=0x80010000, text=b"")
    result = psyq_detect.ExeMatchResult(exe=exe, library_start=0x80067ff8, library_end=0x800806c8,
                                        winners=[], rejected_overlaps=[], gaps=[],
                                        object_matched_bytes=0, library_stats={})
    calls_by_unit = {
        "main": [psyq_detect.Call(caller=0x8001a000, target=0x80070114, kind="jal"),
                 psyq_detect.Call(caller=0x8001a010, target=0x80011000, kind="jal")],  # game .text
        "stage": [psyq_detect.Call(caller=0x80101000, target=0x80070114, kind="jal")],
        "logo": [psyq_detect.Call(caller=0x80012000, target=0x80070114, kind="jal")],  # not resident
    }
    out = psyq_detect.library_call_sites(result, calls_by_unit, {"main", "stage"})
    assert out == {0x80070114: [("main", 0x8001a000), ("stage", 0x80101000)]}


# --- psyq_detect: exact-naming guard and positional names (psyq-cov-r3-task.md) -----------------


def _claim(entry, addr, label_offset, size, cmp, object_start):
    return psyq_detect.SlideClaim(addr=addr, size=size, label_offset=label_offset, entries=[entry],
                                  function=cmp, object_start=object_start, object_similarity=None,
                                  chosen=entry)


def test_named_refuses_a_claim_with_a_differing_immediate():
    entry = _mk_code_entry(_distinct_words(12), [psyq_sigs.Label(name="Mode1", offset=0, size=48)])
    exact = _claim(entry, 0x80010000, 0, 48, psyq_detect.CodeComparison(words=12, eq=12), 0x80010000)
    one_imm = _claim(entry, 0x80010000, 0, 48, psyq_detect.CodeComparison(words=12, eq=11, imm=1), 0x80010000)
    assert exact.named
    assert one_imm.function.similarity == 1.0  # similarity counts the immediate as equal...
    assert not one_imm.named  # ...but a different constant can be a different sibling function


POS_T = 0x80010000


def _positional_setup(label_sizes=(48, 32, 16), fn_bounds=None, words=None, anchor_cmp=None, fn_kw=None):
    """Object Head/_Mid/Tail at POS_T; Head is an exact named anchor claim, the rest are gap functions
    ((a), with `fn_kw[offset]` as extra fields), split at `fn_bounds` (default: at the labels)."""
    offs = [0, 48, 80]
    labels = [psyq_sigs.Label(name=n, offset=o, size=s) for n, o, s in zip(("Head", "_Mid", "Tail"), offs, label_sizes)]
    obj = _distinct_words(24)
    entry = _mk_code_entry(obj, labels)
    exe = psyq_detect.ExeText(name="T.EXE", path=Path("unused"), t_addr=POS_T, text=code_of(words or obj))
    anchor = _claim(entry, POS_T, 0, 48, anchor_cmp or psyq_detect.CodeComparison(words=12, eq=12), POS_T)
    bounds = fn_bounds or [48, 80, 96]
    fns = [_gf(POS_T, 48, cls="b", claim=anchor)]
    for lo, hi in zip(bounds, bounds[1:]):
        fns.append(_gf(POS_T + lo, hi - lo, cls="a", **(fn_kw or {}).get(lo, {})))
    return exe, fns, anchor, entry


def test_positional_names_labels_next_to_an_exact_anchor():
    exe, fns, anchor, _e = _positional_setup()
    accepted, rejected = psyq_detect.positional_names(exe, fns, [anchor], [anchor])
    assert [(p.name, p.start - POS_T, p.end_evidence, p.similarity.similarity) for p in accepted] == [
        ("_Mid", 48, "ends at the label's end", 1.0), ("Tail", 80, "ends at the label's end", 1.0)]
    assert rejected == []
    assert accepted[0].anchors == (("Head", POS_T),)


def test_positional_names_reports_low_similarity_but_does_not_require_it():
    words = _distinct_words(12) + _distinct_words(12, salt=17)  # everything after the anchor is patched
    exe, fns, anchor, _e = _positional_setup(words=words)
    accepted, _rejected = psyq_detect.positional_names(exe, fns, [anchor], [])
    assert [p.name for p in accepted] == ["_Mid", "Tail"]
    assert accepted[0].similarity.similarity < 0.5


def test_positional_names_needs_both_ends_pinned():
    # _Mid ends 4 bytes past its label, so Tail's start is not a function start either
    exe, fns, anchor, _e = _positional_setup(fn_bounds=[48, 84, 96])
    accepted, rejected = psyq_detect.positional_names(exe, fns, [anchor], [])
    assert accepted == []
    assert [(n, a - POS_T) for n, a, _r in rejected] == [("_Mid", 48), ("Tail", 80)]
    assert "falls 0x20 bytes into" in rejected[1][2]  # into the too-long _Mid


def test_positional_names_accepts_an_end_pinned_by_the_next_label():
    # the snapshot's _Mid is 24 bytes (8 bytes of it are padding) and the build's body runs to Tail
    exe, fns, anchor, _e = _positional_setup(label_sizes=(48, 24, 16))
    accepted, _rejected = psyq_detect.positional_names(exe, fns, [anchor], [])
    assert accepted[0].name == "_Mid" and accepted[0].end_evidence == "ends where the next label (`Tail`) starts"


def test_positional_names_needs_an_exact_anchor():
    # 11 of 12 words: named by the sliding search, but not exact enough to pin its neighbours
    exe, fns, anchor, _e = _positional_setup(anchor_cmp=psyq_detect.CodeComparison(words=12, eq=11, diff=1))
    assert anchor.named
    assert psyq_detect.positional_names(exe, fns, [anchor], []) == ([], [])


def test_positional_names_rejects_a_rival_name():
    exe, fns, anchor, entry = _positional_setup()
    other = _mk_code_entry(_distinct_words(8, salt=3), [psyq_sigs.Label(name="Rival", offset=0, size=32)],
                           module="RIVAL.OBJ")
    rival = _claim(other, POS_T + 48, 0, 32, psyq_detect.CodeComparison(words=8, eq=7, diff=1), POS_T + 48)
    accepted, rejected = psyq_detect.positional_names(exe, fns, [anchor], [anchor, rival])
    assert [p.name for p in accepted] == ["Tail"]
    assert rejected[0][:2] == ("_Mid", POS_T + 48) and "`Rival`" in rejected[0][2]


def test_positional_names_rejects_an_internal_name_only_game_code_reaches():
    exe, fns, anchor, _e = _positional_setup(fn_kw={48: {"game_callers": [("main", 0x80012000)]},
                                                    80: {"game_callers": [("main", 0x80012010)]}})
    accepted, rejected = psyq_detect.positional_names(exe, fns, [anchor], [])
    assert [p.name for p in accepted] == ["Tail"]  # a public name: game code calls those
    assert rejected[0][0] == "_Mid" and "only game code" in rejected[0][2]


def test_positional_names_rejects_an_object_exact_matches_place_twice():
    exe, fns, anchor, entry = _positional_setup()
    elsewhere = _claim(entry, POS_T + 0x400, 0, 48, psyq_detect.CodeComparison(words=12, eq=12), POS_T + 0x400)
    elsewhere.entries = anchor.entries  # same byte-identical group, second placement
    accepted, rejected = psyq_detect.positional_names(exe, fns, [anchor, elsewhere], [])
    assert accepted == []
    assert all("more than one address" in r for _n, _a, r in rejected)


def test_render_symbol_file_marks_a_positional_name():
    funcs = [psyq_detect.NamedFunction(name="_SsFoo", addr=0x80070000, size=0x20, library="LIBSND.LIB",
                                        module="FOO.OBJ", version="400", evidence="positional",
                                        note="pinned by exact _SsBar")]
    text = psyq_detect.render_symbol_file(funcs)
    assert "// positional, not a byte match: pinned by exact _SsBar\n_SsFoo = 0x80070000; // type:func size:0x20\n" in text
