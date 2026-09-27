"""Tests for tools/trace_report.py, built entirely on synthetic logs and fixtures -- no game data,
no real extract/us/disc.xml or config/overlays.us.yaml (docs/legal.md)."""
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))
import trace_report  # noqa: E402
import inventory  # noqa: E402


def write_log(tmp_path, lines):
    path = tmp_path / "loader.log"
    path.write_text("\n".join(lines) + "\n")
    return path


def enqueue_line(frame, cycles, helper, selector, ra, a0, lba, size, first4):
    return (f"{frame}\t{cycles}\tenqueue\thelper={helper} selector={selector} ra={ra} a0={a0} "
            f"index={a0} lba={lba} size={size} first4={first4}")


def archive_chunk_line(frame, cycles, ctype, size, sectors, load_addr, path, generation=None):
    """`generation` mirrors `tools/trace/loader.lua`'s own field: present only for a qualifying
    (exact-base, PROGBIN-path) chunk that actually arms a window (review r2 #3); omit it (default) to
    simulate a non-qualifying chunk, which `build_overlay_loads` must skip entirely."""
    line = (f"{frame}\t{cycles}\tarchive_chunk\ttype={ctype} size={size} sectors={sectors} "
            f"load_addr={load_addr} path={path}")
    if generation is not None:
        line += f" generation={generation}"
    return line


def overlay_first_exec_line(frame, cycles, window, pc, ra, call_word, armed_by_load_addr,
                             armed_by_sectors, generation=None):
    """`generation` cites which armed chunk this first-exec is for (review r2 #3); omit it (default)
    to simulate a first-exec with no live generation to pair against."""
    line = (f"{frame}\t{cycles}\toverlay_first_exec\twindow={window} pc={pc} ra={ra} "
            f"call_word={call_word} armed_by_load_addr={armed_by_load_addr} "
            f"armed_by_sectors={armed_by_sectors}")
    if generation is not None:
        line += f" generation={generation}"
    return line


# Test-only window table: same shape as trace_report.overlay_windows()'s real, YAML-derived result,
# but a plain literal here so these tests stay independent of config/overlays.us.yaml's real content.
TEST_WINDOWS = {
    "support": (0x801D8000, 0x4900),
    "stage": (0x80100000, 0x3A000),
    "shl": (0x800D8800, 0x1100),
}

SUPPORT_UNITS = {(0x801D8000, 2048): [("support", "support")]}


# --- parse_log ------------------------------------------------------------------------------------


def test_parse_log_splits_frame_cycles_event_and_kv_fields(tmp_path):
    path = write_log(tmp_path, [enqueue_line(10, 1000, "0x8001d440", 6, "0x80013318", 30, 1888,
                                              3072000, "0x00000001")])
    events = trace_report.parse_log(path)
    assert len(events) == 1
    ev = events[0]
    assert (ev.frame, ev.cycles, ev.name) == (10, 1000, "enqueue")
    assert ev.get("selector") == "6"
    assert ev.get("lba") == "1888"


def test_parse_log_skips_blank_lines(tmp_path):
    path = write_log(tmp_path, ["", enqueue_line(1, 2, "0x1", 4, "0x2", 0, 23, 100, "0x0"), ""])
    events = trace_report.parse_log(path)
    assert len(events) == 1


# --- build_file_requests ----------------------------------------------------------------------------


def test_build_file_requests_resolves_name_from_disc_xml(tmp_path):
    lines = [
        enqueue_line(0, 100, "0x8001d440", 6, "0x80053790", 30, 1888, 3072000, "0x00000001"),
        enqueue_line(0, 200, "0x8001d414", 4, "0x80013328", 29, 1788, 512000, "0x00000002"),
    ]
    path = write_log(tmp_path, lines)
    events = trace_report.parse_log(path)

    offs_to_name = {1888: "CDDATA/DAT/KAIFONT.BIN", 1788: "CDDATA/DAT/INIT_DAT.BIN"}
    rows = trace_report.build_file_requests(events, offs_to_name)
    assert len(rows) == 2
    assert rows[0]["resolved"] is True
    assert rows[0]["name"] == "CDDATA/DAT/KAIFONT.BIN"
    assert rows[0]["index"] == 30
    assert rows[1]["name"] == "CDDATA/DAT/INIT_DAT.BIN"


def test_build_file_requests_flags_out_of_range_index(tmp_path):
    line = ("0\t100\tenqueue\thelper=0x8001d440 selector=6 ra=0x80053790 a0=9000 "
            "index_out_of_range=true")
    path = write_log(tmp_path, [line])
    events = trace_report.parse_log(path)
    rows = trace_report.build_file_requests(events, {})
    assert rows[0]["resolved"] is False
    assert rows[0]["a0"] == "9000"


# --- is_progbin_path / derive_id (task item D: duplicated from tools.inventory) --------------------


PROGBIN_PATHS = [
    r"..\PROGBIN\R3_ST01.BIN",
    r"..\progbin\r3_shl04.bin",
    r"..\progbin\r3_sup.bin",
    r"..\SCR\DATA\ST04.HD2",
    r"SOME\OTHER\FILE.BIN",
    r"PROGBIN\NESTED\DIR\R3_ST00.BIN",
]


def test_is_progbin_path_matches_tools_inventory_exactly():
    for path in PROGBIN_PATHS:
        assert trace_report.is_progbin_path(path) == inventory.is_progbin_path(path), path


def test_derive_id_matches_tools_inventory_exactly():
    for path in [r"..\PROGBIN\R3_ST01.BIN", r"..\progbin\r3_shl04.bin", r"..\progbin\r3_sup.bin"]:
        assert trace_report.derive_id(path) == inventory.derive_id(path), path


# --- load_overlay_units / resolve_overlay_unit (review #3) -----------------------------------------


def test_load_overlay_units_keeps_all_candidates_for_a_shared_key(tmp_path):
    yaml_path = tmp_path / "overlays.yaml"
    yaml_path.write_text(
        "units:\n"
        "- {id: st11, kind: stage, vram: '0x80100000', size: 59392}\n"
        "- {id: st12, kind: stage, vram: '0x80100000', size: 59392}\n"
        "- {id: st16, kind: stage, vram: '0x80100000', size: 59392}\n"
    )
    units = trace_report.load_overlay_units(yaml_path)
    candidates = units[(0x80100000, 59392)]
    assert {c[0] for c in candidates} == {"st11", "st12", "st16"}


def test_resolve_overlay_unit_returns_unambiguous_single_candidate():
    resolved, ambiguous = trace_report.resolve_overlay_unit([("support", "support")], "irrelevant")
    assert resolved == ("support", "support")
    assert ambiguous is None


def test_resolve_overlay_unit_resolves_via_path_derived_id():
    candidates = [("st11", "stage"), ("st12", "stage"), ("st16", "stage")]
    resolved, ambiguous = trace_report.resolve_overlay_unit(candidates, r"..\PROGBIN\R3_ST12.BIN")
    assert resolved == ("st12", "stage")
    assert ambiguous is None


def test_resolve_overlay_unit_reports_explicit_ambiguity_when_path_does_not_disambiguate():
    candidates = [("shl_01", "shl"), ("shl_02", "shl")]
    resolved, ambiguous = trace_report.resolve_overlay_unit(candidates, r"..\progbin\r3_unknown.bin")
    assert resolved is None
    assert ambiguous == candidates


# --- build_overlay_loads (reviews #2, #3, #4) -------------------------------------------------------


def test_build_overlay_loads_pairs_chunk_with_later_first_exec(tmp_path):
    lines = [
        archive_chunk_line(0, 100, 0, 2048, 2, "0x801d8000", r"..\PROGBIN\R3_SUP.BIN", generation=1),
        overlay_first_exec_line(0, 150, "support", "0x801d8130", "0x8001628c", "0x0c0067c4",
                                 "0x801d8000", "2", generation=1),
    ]
    path = write_log(tmp_path, lines)
    events = trace_report.parse_log(path)
    rows = trace_report.build_overlay_loads(events, SUPPORT_UNITS, TEST_WINDOWS)
    assert len(rows) == 1
    row = rows[0]
    assert row["flagged"] is None
    assert row["unit_id"] == "support"
    assert row["load_addr"] == 0x801D8000
    assert row["payload_size"] == 2048


def test_build_overlay_loads_flags_first_exec_with_no_earlier_chunk(tmp_path):
    # No archive_chunk line at all in the "support" window before this first-exec.
    lines = [overlay_first_exec_line(0, 150, "support", "0x801d8130", "0x8001628c", "0x0c0067c4",
                                      "?", "None")]
    path = write_log(tmp_path, lines)
    events = trace_report.parse_log(path)
    rows = trace_report.build_overlay_loads(events, SUPPORT_UNITS, TEST_WINDOWS)
    assert len(rows) == 1
    assert rows[0]["flagged"] == "first_exec_before_load"


def test_build_overlay_loads_mutation_flags_reordered_chunk_after_first_exec(tmp_path):
    """Regression test: a log whose overlay first-exec line comes *before* its own load chunk line
    must be flagged, not silently paired and reported as a real entry -- even though the same chunk
    line is present later in the file. This is what proves build_overlay_loads would actually catch
    a real logging-order bug, not just a missing chunk. Under the generation-based state machine
    (review #4), the later chunk still opens its own generation and, having no exec after it, is
    correctly reported too: as a load with unobserved entry -- never merged back onto the earlier,
    unrelated first-exec."""
    lines = [
        overlay_first_exec_line(0, 150, "support", "0x801d8130", "0x8001628c", "0x0c0067c4",
                                 "0x801d8000", "2", generation=1),
        archive_chunk_line(0, 200, 0, 2048, 2, "0x801d8000", r"..\PROGBIN\R3_SUP.BIN", generation=1),
    ]
    path = write_log(tmp_path, lines)
    events = trace_report.parse_log(path)
    rows = trace_report.build_overlay_loads(events, SUPPORT_UNITS, TEST_WINDOWS)
    assert len(rows) == 2
    assert rows[0]["flagged"] == "first_exec_before_load"
    assert rows[1]["flagged"] == "load_without_observed_entry"


def test_build_overlay_loads_reports_unmatched_unit_without_crashing(tmp_path):
    lines = [
        archive_chunk_line(0, 100, 0, 4096, 3, "0x801d8000", r"..\PROGBIN\R3_SUP.BIN",  # wrong size
                           generation=1),
        overlay_first_exec_line(0, 150, "support", "0x801d8130", "0x8001628c", "0x0c0067c4",
                                 "0x801d8000", "3", generation=1),
    ]
    path = write_log(tmp_path, lines)
    events = trace_report.parse_log(path)
    rows = trace_report.build_overlay_loads(events, SUPPORT_UNITS, TEST_WINDOWS)
    assert rows[0]["flagged"] is None
    assert rows[0]["unit_id"] is None  # (0x801d8000, 4096) isn't in SUPPORT_UNITS -- no match, not a crash


def test_build_overlay_loads_ignores_non_code_chunk_inside_the_window(tmp_path):
    """Review #2's exact repro: a real code load, then a non-code data chunk (like ST04's SCR/DATA/
    ST04.HD2, which lands at a fixed offset *inside* the stage window but not at the window's own
    base and isn't a PROGBIN path) landing in the SAME window before the real first-exec. Attribution
    must stay with the original code load; the data chunk must not open a second generation."""
    stage_units = {(0x80100000, 2048): [("st99", "stage")]}
    lines = [
        archive_chunk_line(0, 100, 0, 2048, 2, "0x80100000", r"..\PROGBIN\R3_ST99.BIN", generation=1),
        archive_chunk_line(0, 120, 1, 4096, 6, "0x80139f00", r"..\SCR\DATA\ST04.HD2"),  # non-code, no generation
        overlay_first_exec_line(0, 150, "stage", "0x80100130", "0x8001f330", "0x0040f809",
                                 "0x80100000", "2", generation=1),
    ]
    path = write_log(tmp_path, lines)
    events = trace_report.parse_log(path)
    rows = trace_report.build_overlay_loads(events, stage_units, TEST_WINDOWS)
    assert len(rows) == 1
    row = rows[0]
    assert row["flagged"] is None
    assert row["unit_id"] == "st99"
    assert row["load_addr"] == 0x80100000
    assert row["chunk_line_no"] == 0  # the real code chunk, not the HD2 data chunk at line_no 1


def test_build_overlay_loads_second_entry_with_nothing_pending_is_flagged_not_misattributed(tmp_path):
    """Review #4's exact sequence: load A -> entry A -> entry B -> load B. Entry A consumes A's
    generation; entry B, arriving before load B, must be flagged, never silently treated as a second
    entry for A. Under review r3 #1's fix, this is `stale_generation` (generation 1 is a real, known
    generation that's simply no longer the window's current pending one -- more precise than the
    older `first_exec_before_load`, which is reserved for a generation that was never loaded at all)."""
    lines = [
        archive_chunk_line(0, 100, 0, 2048, 2, "0x801d8000", r"..\PROGBIN\R3_SUP.BIN",
                           generation=1),  # load A
        overlay_first_exec_line(0, 150, "support", "0x801d8130", "0x8001628c", "0x0c0067c4",
                                 "0x801d8000", "2", generation=1),  # entry A -- consumes generation 1
        overlay_first_exec_line(0, 160, "support", "0x801d8130", "0x8001628c", "0x0c0067c4",
                                 "0x801d8000", "2", generation=1),  # entry B -- generation 1 already consumed
        archive_chunk_line(0, 200, 0, 2048, 2, "0x801d8000", r"..\PROGBIN\R3_SUP.BIN",
                           generation=2),  # load B
    ]
    path = write_log(tmp_path, lines)
    events = trace_report.parse_log(path)
    rows = trace_report.build_overlay_loads(events, SUPPORT_UNITS, TEST_WINDOWS)
    assert len(rows) == 3
    assert rows[0]["flagged"] is None  # load A / entry A
    assert rows[1]["flagged"] == "stale_generation"  # entry B: generation 1 already consumed
    assert rows[2]["flagged"] == "load_without_observed_entry"  # load B, never consumed


def test_build_overlay_loads_flags_attribution_mismatch(tmp_path):
    """The logger's own armed_by_sectors must agree with the chunk that generation actually recorded;
    a disagreement (review #4's "even when B's logged armed_by_sectors disagrees with A") is flagged,
    not silently accepted."""
    lines = [
        archive_chunk_line(0, 100, 0, 2048, 2, "0x801d8000", r"..\PROGBIN\R3_SUP.BIN", generation=1),
        overlay_first_exec_line(0, 150, "support", "0x801d8130", "0x8001628c", "0x0c0067c4",
                                 "0x801d8000", "999", generation=1),  # disagrees with the chunk's real sectors=2
    ]
    path = write_log(tmp_path, lines)
    events = trace_report.parse_log(path)
    rows = trace_report.build_overlay_loads(events, SUPPORT_UNITS, TEST_WINDOWS)
    assert len(rows) == 1
    assert rows[0]["flagged"] == "attribution_mismatch"


def test_build_overlay_loads_same_size_replacement_flags_superseded_load(tmp_path):
    """Review r2 #3's same-size repro: load A -> load B (same address, same sectors) -> entry B. A
    must be reported `replaced_before_entry`, never silently reported as though B's entry were A's."""
    lines = [
        archive_chunk_line(0, 100, 0, 2048, 2, "0x801d8000", r"..\PROGBIN\R3_SUP.BIN",
                           generation=1),  # load A
        archive_chunk_line(0, 120, 0, 2048, 2, "0x801d8000", r"..\PROGBIN\R3_SUP.BIN",
                           generation=2),  # load B, supersedes A before A got an entry
        overlay_first_exec_line(0, 150, "support", "0x801d8130", "0x8001628c", "0x0c0067c4",
                                 "0x801d8000", "2", generation=2),  # entry B
    ]
    path = write_log(tmp_path, lines)
    events = trace_report.parse_log(path)
    rows = trace_report.build_overlay_loads(events, SUPPORT_UNITS, TEST_WINDOWS)
    assert len(rows) == 2
    assert rows[0]["flagged"] == "replaced_before_entry"
    assert rows[0]["chunk_line_no"] == 0  # load A, never load B
    assert rows[1]["flagged"] is None
    assert rows[1]["chunk_line_no"] == 1  # load B, correctly paired with the entry


def test_build_overlay_loads_different_size_replacement_flags_superseded_load(tmp_path):
    """Different-size counterpart: load A (sectors=3) -> load B (sectors=2, same base) -> entry B. The
    old FIFO join wrongly flagged this valid B entry; generation pairing must accept it and report A,
    not B, as superseded."""
    lines = [
        archive_chunk_line(0, 100, 0, 4096, 3, "0x801d8000", r"..\PROGBIN\R3_SUP.BIN",
                           generation=1),  # load A, different size
        archive_chunk_line(0, 120, 0, 2048, 2, "0x801d8000", r"..\PROGBIN\R3_SUP.BIN",
                           generation=2),  # load B
        overlay_first_exec_line(0, 150, "support", "0x801d8130", "0x8001628c", "0x0c0067c4",
                                 "0x801d8000", "2", generation=2),  # entry B
    ]
    path = write_log(tmp_path, lines)
    events = trace_report.parse_log(path)
    rows = trace_report.build_overlay_loads(events, SUPPORT_UNITS, TEST_WINDOWS)
    assert len(rows) == 2
    assert rows[0]["flagged"] == "replaced_before_entry"
    assert rows[0]["payload_size"] == 4096
    assert rows[1]["flagged"] is None
    assert rows[1]["unit_id"] == "support"
    assert rows[1]["payload_size"] == 2048


def test_build_overlay_loads_stale_generation_entry_does_not_consume_the_current_one(tmp_path):
    """Review r3 #1's exact repro: load gen1 -> load gen2 (supersedes gen1) -> entry citing gen1
    (stale: gen1 was already replaced) -> entry citing gen2 (the real, current one). The stale entry
    must be flagged `stale_generation`, must NOT be silently accepted as gen1's real entry, and must
    NOT consume gen2's own still-pending slot -- the following gen2 entry must still pair validly."""
    lines = [
        archive_chunk_line(0, 100, 0, 2048, 2, "0x801d8000", r"..\PROGBIN\R3_SUP.BIN",
                           generation=1),  # load gen1
        archive_chunk_line(0, 120, 0, 2048, 2, "0x801d8000", r"..\PROGBIN\R3_SUP.BIN",
                           generation=2),  # load gen2, supersedes gen1
        overlay_first_exec_line(0, 150, "support", "0x801d8130", "0x8001628c", "0x0c0067c4",
                                 "0x801d8000", "2", generation=1),  # stale: cites the replaced gen1
        overlay_first_exec_line(0, 160, "support", "0x801d8130", "0x8001628c", "0x0c0067c4",
                                 "0x801d8000", "2", generation=2),  # the real, current gen2 entry
    ]
    path = write_log(tmp_path, lines)
    events = trace_report.parse_log(path)
    rows = trace_report.build_overlay_loads(events, SUPPORT_UNITS, TEST_WINDOWS)
    assert len(rows) == 3
    assert rows[0]["flagged"] == "replaced_before_entry"  # gen1's load, superseded
    assert rows[0]["chunk_line_no"] == 0
    assert rows[1]["flagged"] == "stale_generation"  # the gen1-citing entry
    assert rows[1]["chunk_line_no"] == 0
    assert rows[1]["first_exec_line_no"] == 2
    assert rows[2]["flagged"] is None  # the real gen2 entry, still pairs validly
    assert rows[2]["chunk_line_no"] == 1
    assert rows[2]["first_exec_line_no"] == 3


# --- build_flush_events (item A, review r2 #4) ------------------------------------------------------


def test_build_flush_events_pairs_stub_and_bios_hit_within_cycle_bound(tmp_path):
    """The observed real-capture gap (loader-trace r2) was 6 cycles; a valid pair collapses to one
    merged row, not two."""
    lines = [
        "0\t100\tflush_cache\tra=0x8007c16c",
        "0\t106\tbios_flush_cache\tra=0x8007c16c",
    ]
    path = write_log(tmp_path, lines)
    events = trace_report.parse_log(path)
    rows = trace_report.build_flush_events(events)
    assert [r["kind"] for r in rows] == ["paired"]
    assert rows[0]["cycle_gap"] == 6
    assert rows[0]["stub_line_no"] == 0
    assert rows[0]["bios_line_no"] == 1


def test_build_flush_events_keeps_unmatched_bios_call_as_direct(tmp_path):
    lines = ["0\t100\tbios_flush_cache\tra=0x80099999"]
    path = write_log(tmp_path, lines)
    events = trace_report.parse_log(path)
    rows = trace_report.build_flush_events(events)
    assert [r["kind"] for r in rows] == ["direct"]


def test_build_flush_events_rejects_stale_same_address_hit_beyond_cycle_bound(tmp_path):
    """Review r2 #4's exact repro: a stub hit followed much later (~10,000,000 cycles, with an
    intervening heartbeat) by a direct BIOS hit sharing the same $ra must NOT be paired -- it is well
    outside FLUSH_PAIR_MAX_CYCLE_GAP."""
    lines = [
        "0\t100\tflush_cache\tra=0x8007c16c",
        "300\t1000\tframe\theartbeat=true",
        "500\t10000100\tbios_flush_cache\tra=0x8007c16c",
    ]
    path = write_log(tmp_path, lines)
    events = trace_report.parse_log(path)
    rows = trace_report.build_flush_events(events)
    assert [r["kind"] for r in rows] == ["stub_unmatched", "direct"]


def test_build_flush_events_does_not_pair_stub_across_an_interleaved_unrelated_hit(tmp_path):
    """Interleaved hits: an unrelated-$ra BIOS hit lands between a stub hit and a later BIOS hit that
    does share the stub's $ra. The stub's own immediate-next event is the unrelated hit, so it must
    stay unmatched -- it must never reach past that intervening event to pair with the later one."""
    lines = [
        "0\t100\tflush_cache\tra=0x8007c16c",
        "0\t105\tbios_flush_cache\tra=0x80099999",
        "0\t110\tbios_flush_cache\tra=0x8007c16c",
    ]
    path = write_log(tmp_path, lines)
    events = trace_report.parse_log(path)
    rows = trace_report.build_flush_events(events)
    assert [r["kind"] for r in rows] == ["stub_unmatched", "direct", "direct"]


# --- build_stage_entry_checks (item B) ---------------------------------------------------------------


def test_build_stage_entry_checks_flags_v0_matching_slot_word(tmp_path):
    lines = [
        "0\t100\tstage_entry_hook\ts1=1 slot_addr=0x80089718 slot_word=0x80100030 v0=0x80100030",
        "0\t110\tstage_entry_hook\ts1=2 slot_addr=0x8008971c slot_word=0x80100040 v0=0xdeadbeef",
    ]
    path = write_log(tmp_path, lines)
    events = trace_report.parse_log(path)
    rows = trace_report.build_stage_entry_checks(events)
    assert rows[0]["v0_matches_slot_word"] is True
    assert rows[1]["v0_matches_slot_word"] is False


# --- build_other_events -------------------------------------------------------------------------------


def test_build_other_events_selects_set_draw_mode_and_exe_switch_kinds(tmp_path):
    """`set_draw_mode_call` (r2's one-shot get_mode/get_tw auxiliary hooks) was removed in r3 (review
    #5) -- it must no longer be selected, since the event kind itself no longer exists."""
    lines = [
        "0\t100\tflush_cache\tra=0x8007c16c",
        "0\t150\tset_draw_mode\tra=0x800124a4 a0=0x80059b40 a1=0x0 a2=0x0 a3=0x1a",
        "0\t170\texe_switch\tpc=0x80068000",
        "0\t180\tenqueue\thelper=0x8001d440 selector=6 ra=0x1 a0=0",
        "300\t1000\tframe\theartbeat=true",
    ]
    path = write_log(tmp_path, lines)
    events = trace_report.parse_log(path)
    others = trace_report.build_other_events(events)
    assert [ev.name for ev in others] == ["set_draw_mode", "exe_switch"]


# --- decode_mark_name (task loader-trace-marker item A.2/B.2 -- inverse of tools/trace/loader.lua's
# encode_mark_name) --------------------------------------------------------------------------------


def test_decode_mark_name_passes_through_plain_ascii():
    assert trace_report.decode_mark_name("AppleMarket") == "AppleMarket"


def test_decode_mark_name_decodes_percent_escapes_for_space_percent_equals():
    # Mirrors tools/trace/loader.lua's encode_mark_name: space -> %20, % -> %25, = -> %3D.
    assert trace_report.decode_mark_name("Apple%20Market") == "Apple Market"
    assert trace_report.decode_mark_name("100%25") == "100%"
    assert trace_report.decode_mark_name("a%3Db") == "a=b"


def test_decode_mark_name_accepts_lowercase_hex_digits():
    assert trace_report.decode_mark_name("a%3db") == "a=b"


def test_decode_mark_name_decodes_multibyte_utf8_from_per_byte_percent_escapes():
    """The Lua encoder escapes one byte at a time, so a multi-byte UTF-8 character ('e' with an acute
    accent, UTF-8 bytes 0xC3 0xA9) comes through as two separate %XX escapes that must reassemble into
    one character, not two mojibake bytes."""
    assert trace_report.decode_mark_name("Caf%C3%A9") == "Café"


def test_decode_mark_name_decodes_tab_and_newline_escapes():
    assert trace_report.decode_mark_name("a%09b%0Ac") == "a\tb\nc"


# --- build_overlay_loads: savestate_loaded/reset invalidate pending state (task item B.3) ------------


def test_build_overlay_loads_savestate_event_flags_pending_chunk_and_emits_separator(tmp_path):
    lines = [
        archive_chunk_line(0, 100, 0, 2048, 2, "0x801d8000", r"..\PROGBIN\R3_SUP.BIN", generation=1),
        "0\t120\tsavestate_loaded",
    ]
    path = write_log(tmp_path, lines)
    events = trace_report.parse_log(path)
    rows = trace_report.build_overlay_loads(events, SUPPORT_UNITS, TEST_WINDOWS)
    assert len(rows) == 2
    assert rows[0]["flagged"] == "interrupted_by_state_event"
    assert rows[0]["chunk_line_no"] == 0
    assert rows[1] == {"kind": "state_event", "event": "savestate_loaded", "line_no": 1,
                       "frame": 0, "cycles": 120}


def test_build_overlay_loads_reset_event_also_invalidates_pending_state(tmp_path):
    lines = [
        archive_chunk_line(0, 100, 0, 2048, 2, "0x801d8000", r"..\PROGBIN\R3_SUP.BIN", generation=1),
        "0\t120\treset\thard=true",
    ]
    path = write_log(tmp_path, lines)
    events = trace_report.parse_log(path)
    rows = trace_report.build_overlay_loads(events, SUPPORT_UNITS, TEST_WINDOWS)
    assert rows[0]["flagged"] == "interrupted_by_state_event"
    assert rows[1]["kind"] == "state_event"
    assert rows[1]["event"] == "reset"


def test_build_overlay_loads_first_exec_after_state_event_is_not_paired_with_pre_event_load(tmp_path):
    """The exact cross-event pairing bug task item B.3 warns about: a load still pending when a
    save-state loads, then an unrelated first-exec citing that SAME (now-orphaned) generation after the
    event, must never be accepted as that load's real entry."""
    lines = [
        archive_chunk_line(0, 100, 0, 2048, 2, "0x801d8000", r"..\PROGBIN\R3_SUP.BIN", generation=1),
        "0\t120\tsavestate_loaded",
        overlay_first_exec_line(0, 150, "support", "0x801d8130", "0x8001628c", "0x0c0067c4",
                                 "0x801d8000", "2", generation=1),
    ]
    path = write_log(tmp_path, lines)
    events = trace_report.parse_log(path)
    rows = trace_report.build_overlay_loads(events, SUPPORT_UNITS, TEST_WINDOWS)
    assert len(rows) == 3
    assert rows[0]["flagged"] == "interrupted_by_state_event"
    assert rows[1]["kind"] == "state_event"
    assert rows[2]["flagged"] == "stale_generation"  # not silently accepted as a real entry


# --- build_marks (task item B.2/B.3) ------------------------------------------------------------------


def test_build_marks_reports_residency_and_s1_for_a_mark(tmp_path):
    lines = [
        archive_chunk_line(0, 100, 0, 2048, 2, "0x801d8000", r"..\PROGBIN\R3_SUP.BIN", generation=1),
        overlay_first_exec_line(0, 150, "support", "0x801d8130", "0x8001628c", "0x0c0067c4",
                                 "0x801d8000", "2", generation=1),
        "0\t160\tstage_entry_hook\ts1=3 slot_addr=0x80089720 slot_word=0x80100030 v0=0x80100030",
        "0\t200\tmark\tseq=1 name=Apple%20Market",
    ]
    path = write_log(tmp_path, lines)
    events = trace_report.parse_log(path)
    rows = trace_report.build_marks(events, SUPPORT_UNITS, TEST_WINDOWS)
    assert len(rows) == 1
    row = rows[0]
    assert row["kind"] == "mark"
    assert row["seq"] == "1"
    assert row["name"] == "Apple Market"
    assert row["residency"]["support"]["unit_id"] == "support"
    assert row["residency"]["stage"] is None
    assert row["residency"]["shl"] is None
    assert row["s1"] == "3"


def test_build_marks_ignores_a_stale_generation_first_exec(tmp_path):
    """A first-exec that build_overlay_loads would flag stale_generation must not make build_marks
    report a resident unit either -- consistency between the two, task item B.2's own "same generation"
    requirement."""
    lines = [
        archive_chunk_line(0, 100, 0, 2048, 2, "0x801d8000", r"..\PROGBIN\R3_SUP.BIN", generation=1),
        overlay_first_exec_line(0, 110, "support", "0x801d8130", "0x8001628c", "0x0c0067c4",
                                 "0x801d8000", "2", generation=1),  # consumes generation 1
        overlay_first_exec_line(0, 120, "support", "0x801d8130", "0x8001628c", "0x0c0067c4",
                                 "0x801d8000", "2", generation=1),  # stale: already consumed
        "0\t130\tmark\tseq=1 name=Cave",
    ]
    path = write_log(tmp_path, lines)
    events = trace_report.parse_log(path)
    rows = trace_report.build_marks(events, SUPPORT_UNITS, TEST_WINDOWS)
    # The first (real) first-exec still resolves residency; the stale second one changes nothing.
    assert rows[0]["residency"]["support"]["unit_id"] == "support"


def test_build_marks_residency_and_s1_reset_to_unknown_after_savestate(tmp_path):
    lines = [
        archive_chunk_line(0, 100, 0, 2048, 2, "0x801d8000", r"..\PROGBIN\R3_SUP.BIN", generation=1),
        overlay_first_exec_line(0, 150, "support", "0x801d8130", "0x8001628c", "0x0c0067c4",
                                 "0x801d8000", "2", generation=1),
        "0\t155\tstage_entry_hook\ts1=3 slot_addr=0x80089720 slot_word=0x80100030 v0=0x80100030",
        "0\t160\tsavestate_loaded",
        "0\t200\tmark\tseq=1 name=Cave",
    ]
    path = write_log(tmp_path, lines)
    events = trace_report.parse_log(path)
    rows = trace_report.build_marks(events, SUPPORT_UNITS, TEST_WINDOWS)
    assert [r["kind"] for r in rows] == ["state_event", "mark"]
    mark_row = rows[1]
    assert mark_row["residency"]["support"] is None  # unknown, even though it was resident before
    assert mark_row["s1"] is None


def test_build_marks_ignores_a_first_exec_orphaned_by_a_state_event(tmp_path):
    """Same cross-event pairing bug as build_overlay_loads's own test, checked here too since
    build_marks keeps its own parallel generation bookkeeping (not a call into build_overlay_loads)."""
    lines = [
        archive_chunk_line(0, 100, 0, 2048, 2, "0x801d8000", r"..\PROGBIN\R3_SUP.BIN", generation=1),
        "0\t120\tsavestate_loaded",
        overlay_first_exec_line(0, 150, "support", "0x801d8130", "0x8001628c", "0x0c0067c4",
                                 "0x801d8000", "2", generation=1),
        "0\t200\tmark\tseq=1 name=Cave",
    ]
    path = write_log(tmp_path, lines)
    events = trace_report.parse_log(path)
    rows = trace_report.build_marks(events, SUPPORT_UNITS, TEST_WINDOWS)
    mark_row = rows[-1]
    assert mark_row["kind"] == "mark"
    assert mark_row["residency"]["support"] is None


def test_build_marks_residency_is_unknown_between_a_replacement_load_and_its_first_exec(tmp_path):
    """Review r2 #1's exact repro: load A -> entry A (resident=A) -> load B (replaces A's window) ->
    a MARK before B's own entry. The mark must report unknown, not stale A -- the window has already
    been replaced and B hasn't been observed executing yet. A later mark, after B's own entry, recovers
    to B."""
    lines = [
        archive_chunk_line(0, 100, 0, 2048, 2, "0x801d8000", r"..\PROGBIN\R3_SUP.BIN", generation=1),
        overlay_first_exec_line(0, 150, "support", "0x801d8130", "0x8001628c", "0x0c0067c4",
                                 "0x801d8000", "2", generation=1),  # entry A -- resident=A
        archive_chunk_line(0, 200, 0, 2048, 2, "0x801d8000", r"..\PROGBIN\R3_SUP.BIN",
                           generation=2),  # load B, replaces A's window
        "0\t210\tmark\tseq=1 name=Between",  # before B's own entry -- must be unknown, not A
        overlay_first_exec_line(0, 250, "support", "0x801d8130", "0x8001628c", "0x0c0067c4",
                                 "0x801d8000", "2", generation=2),  # entry B -- resident=B
        "0\t260\tmark\tseq=2 name=After",
    ]
    path = write_log(tmp_path, lines)
    events = trace_report.parse_log(path)
    rows = trace_report.build_marks(events, SUPPORT_UNITS, TEST_WINDOWS)
    mark_rows = [r for r in rows if r["kind"] == "mark"]
    assert len(mark_rows) == 2
    assert mark_rows[0]["residency"]["support"] is None  # between replacement and its own entry
    assert mark_rows[1]["residency"]["support"]["unit_id"] == "support"  # recovered after B's entry


def test_build_marks_attribution_mismatch_stays_unknown_and_excludes_the_stage_summary(tmp_path):
    """Review r2 #2's exact repro: a first-exec whose armed_by_sectors disagrees with its own chunk
    (build_overlay_loads would flag this attribution_mismatch) must NOT make build_marks confidently
    report the mismatched unit -- residency stays unknown, and the stage-area summary must not credit
    the mark's area name to that unit either."""
    stage_units = {(0x80100000, 2048): [("st07", "stage")]}
    lines = [
        archive_chunk_line(0, 100, 0, 2048, 2, "0x80100000", r"..\PROGBIN\R3_ST07.BIN", generation=1),
        overlay_first_exec_line(0, 150, "stage", "0x80100130", "0x8001f330", "0x0040f809",
                                 "0x80100000", "999", generation=1),  # disagrees with sectors=2
        "0\t200\tmark\tseq=1 name=Apple%20Market",
    ]
    path = write_log(tmp_path, lines)
    events = trace_report.parse_log(path)
    overlay_rows = trace_report.build_overlay_loads(events, stage_units, TEST_WINDOWS)
    assert overlay_rows[0]["flagged"] == "attribution_mismatch"  # sanity: this really is a mismatch

    marks_rows = trace_report.build_marks(events, stage_units, TEST_WINDOWS)
    mark_row = [r for r in marks_rows if r["kind"] == "mark"][0]
    assert mark_row["residency"]["stage"] is None

    summary = trace_report.build_stage_area_summary(marks_rows)
    assert summary == []  # "Apple Market" must not be credited to st07


def test_build_marks_residency_recovers_after_a_fresh_load_and_first_exec_post_event(tmp_path):
    lines = [
        archive_chunk_line(0, 100, 0, 2048, 2, "0x801d8000", r"..\PROGBIN\R3_SUP.BIN", generation=1),
        overlay_first_exec_line(0, 150, "support", "0x801d8130", "0x8001628c", "0x0c0067c4",
                                 "0x801d8000", "2", generation=1),
        "0\t160\treset\thard=false",
        archive_chunk_line(0, 200, 0, 2048, 2, "0x801d8000", r"..\PROGBIN\R3_SUP.BIN", generation=2),
        overlay_first_exec_line(0, 250, "support", "0x801d8130", "0x8001628c", "0x0c0067c4",
                                 "0x801d8000", "2", generation=2),
        "0\t300\tmark\tseq=1 name=Cave",
    ]
    path = write_log(tmp_path, lines)
    events = trace_report.parse_log(path)
    rows = trace_report.build_marks(events, SUPPORT_UNITS, TEST_WINDOWS)
    mark_row = rows[-1]
    assert mark_row["kind"] == "mark"
    assert mark_row["residency"]["support"]["unit_id"] == "support"


# --- build_warp_events / via_warp marks annotation (task warp r1) --------------------------------------


def test_build_warp_events_parses_armed_cancelled_fired_and_error_kinds(tmp_path):
    lines = [
        "0\t100\twarp_armed\tstage=0x05 area=0x00",
        "0\t110\twarp_cancelled\tstage=0x05 area=0x00",
        "0\t120\twarp_armed\tstage=0x07 area=0x02",
        "10\t500\twarp_fired\tstage=0x07 area=0x02 orig_stage=0x03 orig_area=0x01 frame=10",
        "0\t130\twarp_error\terror=stage_out_of_range value=1f:00",
    ]
    path = write_log(tmp_path, lines)
    events = trace_report.parse_log(path)
    rows = trace_report.build_warp_events(events)
    assert [r["kind"] for r in rows] == ["armed", "cancelled", "armed", "fired", "error"]
    fired = rows[3]
    assert (fired["stage"], fired["area"]) == ("0x07", "0x02")
    assert (fired["orig_stage"], fired["orig_area"]) == ("0x03", "0x01")
    assert fired["frame"] == 10
    err = rows[4]
    assert (err["error"], err["value"]) == ("stage_out_of_range", "1f:00")


def test_build_warp_events_ignores_unrelated_events(tmp_path):
    lines = [
        "0\t100\tstage_entry_hook\ts1=1 slot_addr=0x80089718 slot_word=0x80100030 v0=0x80100030",
        "0\t110\tmark\tseq=1 name=Cave",
    ]
    path = write_log(tmp_path, lines)
    events = trace_report.parse_log(path)
    assert trace_report.build_warp_events(events) == []


def test_build_marks_flags_the_next_stage_entry_after_a_warp_fires_as_reached_by_warp(tmp_path):
    """The one-shot warp (tools/trace/loader.lua) substitutes the current stage/area an instant before
    the stage-entry function itself reads them, so the very next stage_entry_hook after a warp_fired is
    the one the substitution actually landed on -- every mark placed before a LATER stage_entry_hook (or a
    reset/savestate event) should read "reached by warp"; marks before the warp fired, or after a
    later real (non-warp) entry, should not."""
    lines = [
        archive_chunk_line(0, 50, 0, 2048, 2, "0x801d8000", r"..\PROGBIN\R3_SUP.BIN", generation=1),
        overlay_first_exec_line(0, 60, "support", "0x801d8130", "0x8001628c", "0x0c0067c4",
                                 "0x801d8000", "2", generation=1),
        "0\t70\tstage_entry_hook\ts1=1 slot_addr=0x80089718 slot_word=0x80100030 v0=0x80100030",
        "0\t80\tmark\tseq=1 name=BeforeWarp",  # real entry, not warp-driven
        "0\t90\twarp_armed\tstage=0x07 area=0x02",
        "5\t500\twarp_fired\tstage=0x07 area=0x02 orig_stage=0x01 orig_area=0x00 frame=5",
        "5\t510\tstage_entry_hook\ts1=7 slot_addr=0x8008971c slot_word=0x80100040 v0=0x80100040",
        "5\t520\tmark\tseq=2 name=AfterWarp",  # this entry consumed the warp
        "5\t530\tmark\tseq=3 name=StillAfterWarp",  # same entry still in effect
        "5\t540\tstage_entry_hook\ts1=8 slot_addr=0x80089720 slot_word=0x80100050 v0=0x80100050",
        "5\t550\tmark\tseq=4 name=RealDoorAgain",  # a later real entry clears the warp flag
    ]
    path = write_log(tmp_path, lines)
    events = trace_report.parse_log(path)
    rows = trace_report.build_marks(events, SUPPORT_UNITS, TEST_WINDOWS)
    mark_rows = [r for r in rows if r["kind"] == "mark"]
    assert [r["name"] for r in mark_rows] == \
        ["BeforeWarp", "AfterWarp", "StillAfterWarp", "RealDoorAgain"]
    assert [r["via_warp"] for r in mark_rows] == [False, True, True, False]


def test_build_marks_via_warp_resets_on_savestate_loaded(tmp_path):
    lines = [
        "0\t90\twarp_armed\tstage=0x07 area=0x02",
        "5\t500\twarp_fired\tstage=0x07 area=0x02 orig_stage=0x01 orig_area=0x00 frame=5",
        "5\t510\tstage_entry_hook\ts1=7 slot_addr=0x8008971c slot_word=0x80100040 v0=0x80100040",
        "5\t520\tsavestate_loaded",
        "5\t530\tmark\tseq=1 name=AfterLoad",
    ]
    path = write_log(tmp_path, lines)
    events = trace_report.parse_log(path)
    rows = trace_report.build_marks(events, SUPPORT_UNITS, TEST_WINDOWS)
    mark_row = [r for r in rows if r["kind"] == "mark"][0]
    assert mark_row["via_warp"] is False


# --- build_stage_area_summary (task item B.4) ---------------------------------------------------------


def test_build_stage_area_summary_groups_names_by_stage_unit_in_first_seen_order(tmp_path):
    stage_units = {(0x80100000, 2048): [("st07", "stage")]}
    lines = [
        archive_chunk_line(0, 100, 0, 2048, 2, "0x80100000", r"..\PROGBIN\R3_ST07.BIN", generation=1),
        overlay_first_exec_line(0, 150, "stage", "0x80100130", "0x8001f330", "0x0040f809",
                                 "0x80100000", "2", generation=1),
        "0\t200\tmark\tseq=1 name=Apple%20Market",
        "0\t210\tmark\tseq=2 name=Apple%20Market",  # duplicate name, same unit -- collapsed
        "0\t220\tmark\tseq=3 name=Cardon%20Forest",
    ]
    path = write_log(tmp_path, lines)
    events = trace_report.parse_log(path)
    marks_rows = trace_report.build_marks(events, stage_units, TEST_WINDOWS)
    summary = trace_report.build_stage_area_summary(marks_rows)
    assert summary == [("st07", ["Apple Market", "Cardon Forest"])]


def test_build_stage_area_summary_empty_for_no_stage_residency():
    assert trace_report.build_stage_area_summary([]) == []


# --- long-log pairing (task item D: "overlay generation pairing holds up over a long log") -----------


def test_build_overlay_loads_and_build_marks_hold_up_over_a_long_interleaved_log(tmp_path):
    """A synthetic log with 200+ loads across all three windows, the same stage unit reloaded
    repeatedly, several reset events scattered throughout, and marks interspersed -- review r2 #4
    tightens this to exact counts/pairing/residency, not just "no crash, plausible-looking values":
    every load in this fixture gets its own first-exec before the NEXT reset touches its window, so no
    row may be flagged at all (besides the state-event separators themselves), and residency at every
    single mark is computed by an independent oracle built alongside the fixture (not by re-deriving the
    same generation-pairing algorithm under test) and compared exactly."""
    stage_units = {
        (0x80100000, 2048): [("st01", "stage")],
        (0x80100000, 4096): [("st02", "stage")],
    }
    # review r2 #4: sectors=3 resolves to payload (3-1)*0x800=4096, not 1024 -- the old fixture's units
    # key never matched, so SHL never actually resolved (unit_id stayed None) and the test never noticed.
    shl_units = {(0x800D8800, 4096): [("shl_01", "shl")]}
    units = {**SUPPORT_UNITS, **stage_units, **shl_units}

    lines = []
    t = 0
    mark_seq = 0
    n_cycles = 150  # stage(150) + shl(50) + support(30) loads comfortably exceeds 200 total
    # Independent oracle, updated in lockstep with the fixture below using only "did this window get a
    # fresh, cleanly-paired load+exec this cycle" -- never the generation/attribution machinery under
    # test -- so it can catch a real regression there instead of agreeing with it by construction.
    expected_residency = []  # one {"stage": id_or_None, "shl": ..., "support": ...} per mark, in order
    # review r2 review r3 #1: the ordered (window, chunk_line_no, first_exec_line_no, unit_id) tuple for
    # every accepted pairing, recorded from the exact line indices used to build the fixture below (not
    # re-derived from the algorithm under test) -- proves each row pairs with the RIGHT load, not just
    # that some unflagged row exists.
    expected_pairs = []
    oracle = {"stage": None, "shl": None, "support": None}
    reset_cycles = set()

    for i in range(n_cycles):
        # stage: alternate between two differently-sized units sharing the same base (review #3's own
        # shared-key scenario), each fully paired with its own first-exec, every single cycle.
        gen = i + 1
        if i % 2 == 0:
            addr, sectors, path_, unit_id = "0x80100000", 2, r"..\PROGBIN\R3_ST01.BIN", "st01"
        else:
            addr, sectors, path_, unit_id = "0x80100000", 3, r"..\PROGBIN\R3_ST02.BIN", "st02"
        chunk_line = len(lines)
        lines.append(archive_chunk_line(t, t, 0, (sectors - 1) * 0x800, sectors, addr, path_,
                                         generation=gen))
        t += 1
        first_exec_line = len(lines)
        lines.append(overlay_first_exec_line(t, t, "stage", "0x80100130", "0x8001f330",
                                             "0x0040f809", addr, str(sectors), generation=gen))
        t += 1
        oracle["stage"] = unit_id
        expected_pairs.append(("stage", chunk_line, first_exec_line, unit_id))

        # shl: loaded and entered every third cycle.
        if i % 3 == 0:
            chunk_line = len(lines)
            lines.append(archive_chunk_line(t, t, 0, 4096, 3, "0x800d8800",
                                             r"..\PROGBIN\R3_SHL01.BIN", generation=i + 1000))
            t += 1
            first_exec_line = len(lines)
            lines.append(overlay_first_exec_line(t, t, "shl", "0x800d8900", "0x80016000",
                                                 "0x0c000000", "0x800d8800", "3",
                                                 generation=i + 1000))
            t += 1
            oracle["shl"] = "shl_01"
            expected_pairs.append(("shl", chunk_line, first_exec_line, "shl_01"))

        # support: loaded and entered every fifth cycle.
        if i % 5 == 0:
            chunk_line = len(lines)
            lines.append(archive_chunk_line(t, t, 0, 2048, 2, "0x801d8000",
                                             r"..\PROGBIN\R3_SUP.BIN", generation=i + 2000))
            t += 1
            first_exec_line = len(lines)
            lines.append(overlay_first_exec_line(t, t, "support", "0x801d8130", "0x8001628c",
                                                 "0x0c0067c4", "0x801d8000", "2",
                                                 generation=i + 2000))
            t += 1
            oracle["support"] = "support"
            expected_pairs.append(("support", chunk_line, first_exec_line, "support"))

        # a mark every cycle, so residency gets read at every possible state.
        mark_seq += 1
        lines.append(f"{t}\t{t}\tmark\tseq={mark_seq} name=Area%20{i}")
        t += 1
        expected_residency.append(dict(oracle))

        # a reset every eleventh cycle, AFTER this cycle's own loads/first-execs/mark -- so it always
        # interrupts nothing (every window it could touch was already paired above) and only invalidates
        # residency for whichever window doesn't reload next cycle (review's "marks right after state
        # events and before fresh first execs").
        if i % 11 == 10:
            lines.append(f"{t}\t{t}\treset\thard=false")
            t += 1
            reset_cycles.add(i)
            oracle = {"stage": None, "shl": None, "support": None}

    path = write_log(tmp_path, lines)
    events = trace_report.parse_log(path)

    overlay_rows = trace_report.build_overlay_loads(events, units, TEST_WINDOWS)
    state_event_rows = [r for r in overlay_rows if r.get("kind") == "state_event"]
    chunk_outcome_rows = [r for r in overlay_rows if r.get("kind") != "state_event"]
    assert len(state_event_rows) == len(reset_cycles) == 13
    # Every load in this fixture is followed by its own first-exec before any reset can touch its
    # window (a fresh generation is opened and consumed within the same cycle) -- so NO row may be
    # flagged at all, not even interrupted_by_state_event or load_without_observed_entry.
    expected_chunk_rows = n_cycles + len(range(0, n_cycles, 3)) + len(range(0, n_cycles, 5))
    assert len(chunk_outcome_rows) == expected_chunk_rows == 230
    for row in chunk_outcome_rows:
        assert row["flagged"] is None, row
    # review r2 review r3 #1: the complete ordered list of WHICH load each row pairs with which
    # first-exec, and WHICH unit it attributes -- not just "some unflagged row of the right count
    # exists". Reproduces the reviewer's own in-memory repro (chunk_line_no/first_exec_line_no
    # replaced by 999999, unit_id replaced by "wrong_unit") as an assertion that would have failed it.
    actual_pairs = [(r["window"], r["chunk_line_no"], r["first_exec_line_no"], r["unit_id"])
                    for r in chunk_outcome_rows]
    assert actual_pairs == expected_pairs

    marks_rows = trace_report.build_marks(events, units, TEST_WINDOWS)
    mark_rows_only = [r for r in marks_rows if r["kind"] == "mark"]
    marks_state_events = [r for r in marks_rows if r["kind"] == "state_event"]
    assert len(mark_rows_only) == mark_seq == n_cycles
    assert len(marks_state_events) == len(reset_cycles)

    for i, (row, expected) in enumerate(zip(mark_rows_only, expected_residency)):
        for win in ("stage", "shl", "support"):
            actual = row["residency"][win]
            if expected[win] is None:
                assert actual is None, (i, win, row)
            else:
                assert actual is not None and actual["unit_id"] == expected[win], (i, win, row)

    summary = trace_report.build_stage_area_summary(marks_rows)
    expected_summary = [
        ("st01", [f"Area {i}" for i in range(0, n_cycles, 2)]),
        ("st02", [f"Area {i}" for i in range(1, n_cycles, 2)]),
    ]
    assert summary == expected_summary
