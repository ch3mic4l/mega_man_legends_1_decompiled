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
