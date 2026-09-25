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
    assert text.startswith("#")  # header comments, per the module's own format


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
