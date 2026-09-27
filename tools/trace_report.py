#!/usr/bin/env python3
"""Parses a tools/trace/loader.lua log (tab-separated `frame cycles event key=value ...` lines,
see tools/trace/README.md) and prints, in order: (a) file requests with the name resolved from LBA
via `extract/us/disc.xml`, (b) overlay loads with their matched unit (`config/overlays.us.yaml`) and
first-exec evidence, (c) flush events (Psy-Q stub + direct BIOS, de-duplicated), (d) stage-entry hook
checks, (e) SetDrawMode / exe-switch events, (f) stage-warp arm/cancel/fire/error events (task warp
r1), (g) user-placed area marks and the unit resident in each overlay window at that point, annotated
"(reached by warp)" when the most recent stage entry was substituted by an armed warp rather than a
real door (phase B, GUI play sessions only -- empty for a phase-A headless log), (h) a stage-unit ->
area-name summary (the raw input for docs/stages.md, out of scope here). Never touches game bytes --
only what the log already recorded (addresses, sizes, counts, printable path strings).

Usage:
  trace_report.py path/to/loader.log [--requests] [--overlay-loads] [--flush] [--stage-entry]
                                      [--other] [--warp] [--marks] [--stage-summary]
  (no section flag prints every section, same as before phase B added the last two)
"""
import argparse
import re
import sys
import xml.etree.ElementTree as ET
from pathlib import Path, PureWindowsPath

import yaml

ROOT = Path(__file__).resolve().parents[1]
DISC_XML_PATH = ROOT / "extract" / "us" / "disc.xml"
OVERLAYS_YAML_PATH = ROOT / "config" / "overlays.us.yaml"

sys.path.insert(0, str(ROOT / "tools"))
import gen_overlay_windows as _gow  # noqa: E402
# Single source, shared with tools/trace/loader.lua via its generated tools/trace/overlay_windows.lua
# snapshot, for the "expected base" half of the overlay-code-chunk qualification (task loader-trace r2
# item D). tools/gen_overlay_windows.py itself derives this from config/overlays.us.yaml, and
# tests/test_gen_overlay_windows.py keeps the generated Lua snapshot honest against it.

ARCHIVE_CHUNK_HEADER_SIZE = 0x800

# Max real payload per kind (docs/memory-map.md) -- only used to bucket an address into a named
# window for display/logging purposes (e.g. so a non-qualifying data chunk like ST04.HD2 is still
# recognizable as "landed inside the stage window"). The actual code-vs-data qualification below does
# NOT rely on this range at all: it requires an EXACT base match plus is_progbin_path (review #2), not
# "anywhere in this window".
WINDOW_SIZES = {"stage": 0x3A000, "shl": 0x1100, "support": 0x4900}


def overlay_windows() -> dict:
    """`{kind: (base_int, size)}`, base from tools/gen_overlay_windows.compute_bases()."""
    bases = _gow.compute_bases()
    return {kind: (int(bases[kind], 16), WINDOW_SIZES[kind]) for kind in WINDOW_SIZES}


def window_for(addr: int, windows: dict):
    for name, (base, size) in windows.items():
        if base <= addr < base + size:
            return name
    return None


# --- duplicated from tools/inventory.py (task item D) ----------------------------------------------
#
# tools/inventory.py imports `rabbitizer` (a disassembler) at module scope -- a heavy compiled
# dependency this simple log-report tool doesn't need for two pure string functions. Duplicated here
# instead of imported; tests/test_trace_report.py checks both copies against the real
# tools.inventory.is_progbin_path/derive_id directly, so this can't silently drift.

def is_progbin_path(path: str) -> bool:
    """CODE-vs-DATA path rule: a PROGBIN/progbin directory component and a .BIN/.bin extension."""
    p = PureWindowsPath(path)
    if p.suffix.lower() != ".bin":
        return False
    return any(part.lower() == "progbin" for part in p.parts[:-1])


_PERCENT_ESCAPE_RE = re.compile(r"%([0-9A-Fa-f]{2})")


def decode_mark_name(token: str) -> str:
    """Inverse of tools/trace/loader.lua's `encode_mark_name` (task loader-trace-marker item A.2):
    that Lua function percent-encodes space, `%`, `=`, tab, newline and any byte outside printable
    ASCII (0x21-0x7E) one byte at a time, so a multi-byte UTF-8 character typed into the marker window
    comes through as several separate `%XX` escapes, not one. This rebuilds the original byte string
    from those escapes (falling back to plain ASCII bytes for everything else, which is all the Lua
    side ever leaves unescaped) and decodes the result as UTF-8, so a real multi-byte name round-trips
    intact; anything that isn't valid UTF-8 (not expected from the Lua encoder, but this must never
    crash the report over it) is replaced, not raised."""
    out = bytearray()
    i = 0
    while i < len(token):
        c = token[i]
        m = _PERCENT_ESCAPE_RE.match(token, i)
        if m:
            out.append(int(m.group(1), 16))
            i = m.end()
        else:
            out.extend(c.encode("ascii", errors="replace"))
            i += 1
    return out.decode("utf-8", errors="replace")


def derive_id(path: str) -> str:
    """A stable, readable id from a CODE unit's own path, e.g. R3_ST00.BIN -> st00,
    r3_shl02.bin -> shl_02, r3_sup.bin -> support."""
    base = PureWindowsPath(path).stem.lower()
    if base.startswith("r3_"):
        base = base[3:]
    if base == "sup":
        return "support"
    if base.startswith("shl"):
        return f"shl_{base[3:]}"
    return base


class Event:
    __slots__ = ("line_no", "frame", "cycles", "name", "fields")

    def __init__(self, line_no, frame, cycles, name, fields):
        self.line_no = line_no
        self.frame = frame
        self.cycles = cycles
        self.name = name
        self.fields = fields

    def get(self, key, default=None):
        return self.fields.get(key, default)


def parse_log(path: Path) -> list:
    """One `Event` per non-blank line -- `line_no` is the event's position in the log (0-based),
    the authoritative execution order this module reasons about everywhere (ties or out-of-order
    `cycles` are a fact about the log, not something this parser second-guesses)."""
    events = []
    for line_no, line in enumerate(path.read_text().splitlines()):
        if not line.strip():
            continue
        frame_s, cycles_s, name, rest = (line.split("\t", 3) + [""])[:4]
        fields = {}
        for tok in rest.split(" "):
            if not tok or "=" not in tok:
                continue
            k, v = tok.split("=", 1)
            fields[k] = v
        events.append(Event(line_no, int(frame_s), int(cycles_s), name, fields))
    return events


def parse_disc_xml(path: Path) -> dict:
    """`{lba: name}`, same join key/convention as `tools/bootflow.py`'s `parse_disc_xml`."""
    root = ET.parse(path).getroot()
    return {int(el.attrib["offs"]): el.attrib["name"] for el in root.findall(".//file")}


def load_overlay_units(path: Path) -> dict:
    """`{(vram_int, payload_size): [(id, kind), ...]}` -- ALL candidates sharing a key are kept, not
    silently overwritten (review #3): st11/st12/st16 share (0x80100000, 59392); all twelve shl units
    collapse to just two (vram,size) keys. `payload_size` matches tools/inventory.py's own convention
    ((sectors - 1) * ARCHIVE_CHUNK_HEADER_SIZE, i.e. the archive's own +0x8 sector count including the
    header, not the header's generic +0x4 size field -- tools/mmlarc.py)."""
    data = yaml.safe_load(path.read_text())
    out = {}
    for u in data["units"]:
        key = (int(u["vram"], 16), u["size"])
        out.setdefault(key, []).append((u["id"], u["kind"]))
    return out


def resolve_overlay_unit(candidates: list, path: str):
    """Resolves a (vram, payload_size) key's candidate list using the chunk's own archive path
    (review #3): a single candidate is unambiguous outright; multiple candidates are resolved via
    `derive_id(path)` when it names exactly one of them. Otherwise returns `(None, candidates)` --
    the full candidate set is preserved and reported as an explicit ambiguous set, never silently
    collapsed to "the last one seen"."""
    if len(candidates) == 1:
        return candidates[0], None
    derived = derive_id(path) if path else None
    matches = [c for c in candidates if c[0] == derived]
    if len(matches) == 1:
        return matches[0], None
    return None, candidates


def build_file_requests(events: list, offs_to_name: dict) -> list:
    rows = []
    for ev in events:
        if ev.name != "enqueue":
            continue
        row = {
            "line_no": ev.line_no,
            "frame": ev.frame,
            "cycles": ev.cycles,
            "helper": ev.get("helper"),
            "selector": ev.get("selector"),
            "ra": ev.get("ra"),
            "a0": ev.get("a0"),
        }
        if ev.get("index_out_of_range") == "true":
            row["resolved"] = False
        else:
            lba = int(ev.get("lba"))
            row["resolved"] = True
            row["index"] = int(ev.get("index"))
            row["lba"] = lba
            row["size"] = int(ev.get("size"))
            row["first4"] = ev.get("first4")
            row["name"] = offs_to_name.get(lba)
        rows.append(row)
    return rows


def _process_overlay_and_mark_events(events: list, units: dict, windows: dict):
    """The single pairing/validation pass behind both `build_overlay_loads` and `build_marks` (review
    r2 #1/#2): before this fix, `build_marks` kept its own second, parallel state machine that re-derived
    generation matching but explicitly skipped the armed-address/sector cross-check, so a mismatched
    attribution `build_overlay_loads` correctly flagged could still make `build_marks` confidently report
    a resident unit. Now there is exactly one loop computing chunk/first-exec outcomes, and Marks
    residency is read off the SAME `resident` state this loop updates as a side effect -- not
    recomputed a second time.

    Generation-keyed, latest-load-wins pairing (review r2 #3). `loader.lua` keeps exactly ONE pending
    "armed" slot per window, not a queue: a second qualifying chunk landing while the first is still
    unconsumed overwrites that slot outright (review #2's own re-arm logic). Both `archive_chunk` and
    `overlay_first_exec` events carry an explicit `generation` field (`tools/trace/loader.lua`)
    identifying which load a first-exec is really for; this pairs on that id directly instead of
    re-deriving order from log position.

    A pending generation superseded by a newer qualifying chunk before its own first-exec arrives is
    reported as `replaced_before_entry`. A first-exec whose `generation` doesn't resolve to any known
    chunk record at all is `first_exec_before_load`. One whose generation *is* known but is no longer
    the window's current pending chunk is `stale_generation` (review r3 #1): `by_key` is kept as an
    append-only history (never pruned) precisely so this case can be told apart from "no such generation
    was ever loaded"; a stale-generation first-exec is reported but does not consume the window's actual
    current pending generation, and -- being a redundant/late hit for content that is already correctly
    accounted for, not a sign anything actually changed -- does not touch `resident` either way (task
    loader-trace-marker's own build_marks test already established this: "the stale one changes
    nothing"). Anything still pending at end-of-log is `load_without_observed_entry`.

    Window residency (`resident[win]`, used only by `build_marks`) is `None` (unknown) from the moment
    a qualifying chunk lands -- review r2 #1: a load always means "what's here is now unknown" until
    that SAME chunk earns a real entry -- until its own first-exec both matches the window's current
    generation AND passes the identical armed-address/sector attribution check `build_overlay_loads`
    itself uses (review r2 #2): an `attribution_mismatch` leaves residency at `None`, exactly like an
    unresolved load, rather than confidently naming the mismatched unit.

    A `savestate_loaded`/`reset` event (task loader-trace-marker item B.3) invalidates every window's
    currently-pending chunk the same way a later load supersedes it, AND clears residency for every
    window: `tools/trace/loader.lua`'s own bookkeeping is script-local Lua state, untouched by a RAM
    swap or reset, so a window still armed (or still reporting stale residency) at that moment could
    otherwise fire on whatever the resumed/reset execution happens to pass through next -- exactly the
    "pairs a load from before the event with a first exec after it" bug the task warns about. Any window
    with a chunk still pending at that point is flagged `interrupted_by_state_event`. The event itself is
    reported as its own `{"kind": "state_event", ...}` row in both output streams, in log order, so the
    report can render it as a separator in either section. The same reasoning is why `loader.lua` itself
    cancels an armed-but-unfired warp on this event (tools/trace/loader.lua, the Reset/SaveStateLoaded
    listeners) -- there is nothing further for this function to invalidate for that case, since a
    cancelled warp never reaches `warp_fired`.

    A `warp_fired` event (task warp r1) marks the *next* `stage_entry_hook` as warp-driven rather than
    door-driven -- one-shot, matching `loader.lua`'s own one-shot warp: `warp_pending_since_last_entry`
    latches true on `warp_fired` and is consumed (reset to false) by the very next `stage_entry_hook`,
    whose own `last_stage_entry_was_warp` outcome then applies to every mark placed before a *later*
    `stage_entry_hook` or `savestate_loaded`/`reset` event changes it again -- the same "sticks until the
    next real transition" convention `last_stage_entry_s1` already uses for the plain `s1` value.

    Returns `(overlay_rows, mark_rows)`."""
    current = {name: None for name in windows}  # window -> pending chunk dict, or None
    resident = {name: None for name in windows}  # window -> chunk dict resolved by an ACCEPTED entry, or None
    by_key = {}  # (window, generation) -> chunk dict, kept even once superseded/consumed (review r3 #1)
    last_stage_entry_s1 = None
    warp_pending_since_last_entry = False
    last_stage_entry_was_warp = None
    overlay_rows = []
    mark_rows = []

    def resolve(load_addr, sectors, path):
        payload_size = (sectors - 1) * ARCHIVE_CHUNK_HEADER_SIZE
        resolved, ambiguous = resolve_overlay_unit(units.get((load_addr, payload_size), []), path)
        return {
            "payload_size": payload_size,
            "unit_id": resolved[0] if resolved else None,
            "unit_kind": resolved[1] if resolved else None,
            "ambiguous_candidates": ambiguous,
        }

    def unmatched_row(chunk, flagged):
        return {
            "window": chunk["window"], "flagged": flagged,
            "chunk_line_no": chunk["chunk_line_no"], "load_addr": chunk["load_addr"],
            "payload_size": chunk["payload_size"], "unit_id": chunk["unit_id"],
            "unit_kind": chunk["unit_kind"], "ambiguous_candidates": chunk["ambiguous_candidates"],
            "path": chunk["path"],
        }

    for ev in events:
        if ev.name == "archive_chunk":
            if ev.get("generation") is None:
                continue  # non-qualifying chunk (review #2) -- never opens/replaces a generation
            load_addr = int(ev.get("load_addr"), 16)
            win = window_for(load_addr, windows)
            sectors = int(ev.get("sectors"))
            path = ev.get("path", "")
            gen = int(ev.get("generation"))
            chunk = {
                "window": win, "generation": gen, "chunk_line_no": ev.line_no,
                "load_addr": load_addr, "sectors": sectors, "path": path,
                **resolve(load_addr, sectors, path),
            }
            by_key[(win, gen)] = chunk
            superseded = current[win]
            if superseded is not None:
                overlay_rows.append(unmatched_row(superseded, "replaced_before_entry"))
            current[win] = chunk
            if win in resident:
                resident[win] = None  # review r2 #1: a qualifying load always clears residency
        elif ev.name == "overlay_first_exec":
            win = ev.get("window")
            gen_field = ev.get("generation")
            gen = int(gen_field) if gen_field not in (None, "nil") else None
            chunk = by_key.get((win, gen)) if gen is not None else None
            if chunk is None:
                overlay_rows.append({
                    "window": win, "flagged": "first_exec_before_load",
                    "first_exec_line_no": ev.line_no, "pc": ev.get("pc"), "ra": ev.get("ra"),
                    "call_word": ev.get("call_word"),
                })
                continue
            if current[win] is not chunk:
                # This generation was real, but a later load already superseded it (its own
                # replaced_before_entry row already reported that) -- review r3 #1: it must not be
                # accepted as a valid entry, and must not consume the window's actual current chunk.
                overlay_rows.append({
                    "window": win, "flagged": "stale_generation",
                    "chunk_line_no": chunk["chunk_line_no"], "first_exec_line_no": ev.line_no,
                    "load_addr": chunk["load_addr"], "payload_size": chunk["payload_size"],
                    "unit_id": chunk["unit_id"], "unit_kind": chunk["unit_kind"],
                    "ambiguous_candidates": chunk["ambiguous_candidates"], "path": chunk["path"],
                    "pc": ev.get("pc"), "ra": ev.get("ra"), "call_word": ev.get("call_word"),
                })
                continue
            armed_load_addr = ev.get("armed_by_load_addr")
            armed_sectors = ev.get("armed_by_sectors")
            attribution_ok = (
                armed_load_addr == "0x{:08x}".format(chunk["load_addr"])
                and armed_sectors == str(chunk["sectors"])
            )
            overlay_rows.append({
                "window": win, "flagged": None if attribution_ok else "attribution_mismatch",
                "chunk_line_no": chunk["chunk_line_no"], "first_exec_line_no": ev.line_no,
                "load_addr": chunk["load_addr"], "payload_size": chunk["payload_size"],
                "unit_id": chunk["unit_id"], "unit_kind": chunk["unit_kind"],
                "ambiguous_candidates": chunk["ambiguous_candidates"], "path": chunk["path"],
                "pc": ev.get("pc"), "ra": ev.get("ra"), "call_word": ev.get("call_word"),
                "armed_by_load_addr": armed_load_addr, "armed_by_sectors": armed_sectors,
            })
            current[win] = None
            if attribution_ok and win in resident:  # review r2 #2: only an accepted pairing sets residency
                resident[win] = chunk
        elif ev.name == "stage_entry_hook":
            last_stage_entry_s1 = ev.get("s1")
            last_stage_entry_was_warp = warp_pending_since_last_entry
            warp_pending_since_last_entry = False
        elif ev.name == "warp_fired":
            warp_pending_since_last_entry = True
        elif ev.name in ("savestate_loaded", "reset"):
            for win, chunk in current.items():
                if chunk is not None:
                    overlay_rows.append(unmatched_row(chunk, "interrupted_by_state_event"))
                    current[win] = None
            sep = {"kind": "state_event", "event": ev.name, "line_no": ev.line_no,
                   "frame": ev.frame, "cycles": ev.cycles}
            overlay_rows.append(sep)
            mark_rows.append(dict(sep))
            for win in resident:
                resident[win] = None
            last_stage_entry_s1 = None
            warp_pending_since_last_entry = False
            last_stage_entry_was_warp = None
        elif ev.name == "mark":
            mark_rows.append({
                "kind": "mark", "line_no": ev.line_no, "frame": ev.frame, "cycles": ev.cycles,
                "seq": ev.get("seq"), "name": decode_mark_name(ev.get("name", "")),
                "residency": {w: (dict(r) if r is not None else None) for w, r in resident.items()},
                "s1": last_stage_entry_s1,
                "via_warp": bool(last_stage_entry_was_warp),
            })

    for chunk in current.values():
        if chunk is not None:
            overlay_rows.append(unmatched_row(chunk, "load_without_observed_entry"))

    return overlay_rows, mark_rows


def build_overlay_loads(events: list, units: dict, windows: dict) -> list:
    """Chunk-load / first-exec outcome rows, in log order (see `_process_overlay_and_mark_events`)."""
    overlay_rows, _ = _process_overlay_and_mark_events(events, units, windows)
    return overlay_rows


# The Psy-Q stub (tools/trace/loader.lua's FlushCache comment) is exactly 3 static instructions
# (addiu $t2,$zero,0xA0 / jr $t2 / addiu $t1,$zero,0x44 in the delay slot) executed back-to-back with
# no branches, loads or stalls between the stub hook firing and the A0 vector being reached -- the
# real capture (loader-trace r2) observed a 6-cycle gap for this exact pair. 64 cycles comfortably
# covers any per-instruction cycle-cost variation the interpreter might apply, while still rejecting a
# hit many orders of magnitude later (review r2 #4's ~10,000,000-cycle stale-hit reproduction).
FLUSH_PAIR_MAX_CYCLE_GAP = 64


def build_flush_events(events: list) -> list:
    """Pairs a Psy-Q stub hit with a direct-BIOS-vector hit into ONE logical flush event (review r2
    #4), but only when the BIOS hit is the very NEXT flush-related event after the stub hit (not
    merely a later one sharing its `$ra` -- review #4's stale-hit reproduction had exactly that: a
    matching `$ra` but a ~10,000,000-cycle gap with an intervening heartbeat), its `$ra` matches the
    stub hit's exactly, AND it falls within `FLUSH_PAIR_MAX_CYCLE_GAP` emulated cycles. A valid pair
    becomes a single row citing both log lines (`kind="paired"`); an unmatched stub hit or an unmatched
    direct BIOS hit is reported on its own (`"stub_unmatched"`/`"direct"`), never silently paired or
    dropped -- review #9: the logger only ever watched the stub, so absence of a stub hit never
    established absence of flushing in general."""
    flush_events = [ev for ev in events if ev.name in ("flush_cache", "bios_flush_cache")]
    rows = []
    i = 0
    while i < len(flush_events):
        ev = flush_events[i]
        if ev.name == "flush_cache":
            nxt = flush_events[i + 1] if i + 1 < len(flush_events) else None
            if (nxt is not None and nxt.name == "bios_flush_cache" and nxt.get("ra") == ev.get("ra")
                    and nxt.cycles - ev.cycles <= FLUSH_PAIR_MAX_CYCLE_GAP):
                rows.append({
                    "kind": "paired", "ra": ev.get("ra"),
                    "stub_line_no": ev.line_no, "bios_line_no": nxt.line_no,
                    "frame": ev.frame, "cycles": ev.cycles, "cycle_gap": nxt.cycles - ev.cycles,
                })
                i += 2
                continue
            rows.append({"kind": "stub_unmatched", "ra": ev.get("ra"), "line_no": ev.line_no,
                         "frame": ev.frame, "cycles": ev.cycles})
            i += 1
        else:
            rows.append({"kind": "direct", "ra": ev.get("ra"), "line_no": ev.line_no,
                         "frame": ev.frame, "cycles": ev.cycles})
            i += 1
    return rows


def build_stage_entry_checks(events: list) -> list:
    """One row per `stage_entry_hook` hit (review #8/item B), with the report's required check --
    does $v0 (the jalr's own target register) equal the resident-table slot word read at the same
    hook -- computed here from the logged fields, not asserted blind."""
    rows = []
    for ev in events:
        if ev.name != "stage_entry_hook":
            continue
        slot_word = ev.get("slot_word")
        v0 = ev.get("v0")
        rows.append({
            "line_no": ev.line_no, "frame": ev.frame, "cycles": ev.cycles,
            "s1": ev.get("s1"), "slot_addr": ev.get("slot_addr"),
            "slot_word": slot_word, "v0": v0,
            "v0_matches_slot_word": slot_word == v0,
        })
    return rows


def build_other_events(events: list) -> list:
    """`set_draw_mode_call` (r2's one-shot get_mode/get_tw auxiliary hooks) was removed in r3 (review
    #5) -- those two calls are established statically instead (see tools/trace/loader.lua's
    SetDrawMode comment), not dynamically, so no event kind for them exists to select here anymore."""
    kinds = {"set_draw_mode", "exe_switch"}
    return [ev for ev in events if ev.name in kinds]


def build_warp_events(events: list) -> list:
    """One row per stage-warp arm/cancel/fire/error event (task warp r1, `tools/trace/loader.lua`'s
    `warp_armed`/`warp_cancelled`/`warp_fired`/`warp_error` log lines), in log order. `stage`/`area`
    (and, for a fire, `orig_stage`/`orig_area`) are kept as the hex strings the log already carries
    (e.g. `0x05`) -- this module never re-decodes or re-encodes them, only displays what was logged.
    An error's `value` IS decoded (task warp r2 review #1): a GUI-arm rejection logs the raw text the
    user actually typed into the stage/area boxes (unlike `MML_TRACE_WARP`'s own value, which is
    already a plain `SS:AA` env-var string), so `loader.lua` percent-encodes it the same way a mark
    name is encoded, and this is its one and only decode site."""
    kinds = {"warp_armed": "armed", "warp_cancelled": "cancelled",
             "warp_fired": "fired", "warp_error": "error"}
    rows = []
    for ev in events:
        kind = kinds.get(ev.name)
        if kind is None:
            continue
        row = {"kind": kind, "line_no": ev.line_no, "frame": ev.frame, "cycles": ev.cycles}
        if kind == "error":
            row["error"] = ev.get("error")
            row["value"] = decode_mark_name(ev.get("value", ""))
        else:
            row["stage"] = ev.get("stage")
            row["area"] = ev.get("area")
            if kind == "fired":
                row["orig_stage"] = ev.get("orig_stage")
                row["orig_area"] = ev.get("orig_area")
        rows.append(row)
    return rows


def build_marks(events: list, units: dict, windows: dict) -> list:
    """One `{"kind": "mark", ...}` row per user-placed `mark` event (task loader-trace-marker item B.2,
    GUI phase B), plus one `{"kind": "state_event", ...}` separator row per `savestate_loaded`/`reset`
    (item B.3) -- rows come back in log order, same mixed-shape convention as `build_overlay_loads`.

    Review r2 #1/#2: this used to keep its own second, parallel pairing/validation state machine
    (skipping the armed-address/sector attribution check `build_overlay_loads` does, and never clearing
    residency on a fresh load) -- now it's a thin wrapper over `_process_overlay_and_mark_events`, the
    exact same pass `build_overlay_loads` uses, so residency can only ever come from that one shared,
    fully-validated `resident` state. See that function's docstring for the residency rules."""
    _, mark_rows = _process_overlay_and_mark_events(events, units, windows)
    return mark_rows


def build_stage_area_summary(marks_rows: list) -> list:
    """Task loader-trace-marker item B.4: `[(unit_id, [name, ...]), ...]` -- for each stage unit that
    was resident (see `build_marks`) at one or more marks, the area names seen while it was resident,
    in first-seen order with exact repeats collapsed (the user marking the same area twice shouldn't
    duplicate it here). Units are listed in the order they were first seen. This is the raw input for
    docs/stages.md (out of scope for this task)."""
    order = []
    names_by_unit = {}
    for row in marks_rows:
        if row["kind"] != "mark":
            continue
        stage = row["residency"].get("stage")
        if not stage or not stage.get("unit_id"):
            continue
        unit_id = stage["unit_id"]
        if unit_id not in names_by_unit:
            names_by_unit[unit_id] = []
            order.append(unit_id)
        if row["name"] not in names_by_unit[unit_id]:
            names_by_unit[unit_id].append(row["name"])
    return [(unit_id, names_by_unit[unit_id]) for unit_id in order]


def _unit_label(row: dict) -> str:
    if row["unit_id"]:
        return f"unit={row['unit_id']} kind={row['unit_kind']}"
    if row.get("ambiguous_candidates"):
        ids = ",".join(c[0] for c in row["ambiguous_candidates"])
        return f"unit=AMBIGUOUS({ids})"
    return "unit=(no config/overlays.us.yaml match)"


def _state_event_line(row: dict) -> str:
    return f"--- {row['event']} (line={row['line_no']} frame={row['frame']} cycles={row['cycles']}) ---"


# Canonical section order/flags (task loader-trace-marker item B.2: "a --help-listed section flag
# like the others" -- every section gets one, not just the new Marks one, so that's actually true).
# `flag` is the argparse dest (after `-` -> `_`); `title` is each section's own header line.
SECTIONS = [
    ("requests", "File requests (in log order)"),
    ("overlay_loads", "Overlay loads (in log order)"),
    ("flush", "Flush events (stub + direct BIOS A0, paired where the bound/next-event/ra checks agree)"),
    ("stage_entry", "Stage-entry hook checks (0x8001f328)"),
    ("other", "SetDrawMode / exe-switch events (in log order)"),
    ("warp", "Stage-warp arm/cancel/fire/error events (in log order)"),
    ("marks", "Marks (in log order, GUI phase B)"),
    ("stage_summary", "Stage -> area summary (raw input for docs/stages.md, GUI phase B)"),
]


def render(events: list, sections: list = None) -> str:
    """`sections` is a subset of the first element of each `SECTIONS` tuple, in any order (rendered in
    `SECTIONS`'s own canonical order regardless); `None` (the default) renders all of them."""
    selected = set(sections) if sections is not None else {name for name, _ in SECTIONS}

    offs_to_name = parse_disc_xml(DISC_XML_PATH) if DISC_XML_PATH.exists() else {}
    units = load_overlay_units(OVERLAYS_YAML_PATH) if OVERLAYS_YAML_PATH.exists() else {}
    windows = overlay_windows()

    blocks = []

    if "requests" in selected:
        lines = []
        for i, row in enumerate(build_file_requests(events, offs_to_name), 1):
            if row["resolved"]:
                lines.append(f"{i}. line={row['line_no']} frame={row['frame']} cycles={row['cycles']} "
                             f"helper={row['helper']} selector={row['selector']} ra={row['ra']} "
                             f"index={row['index']} lba={row['lba']} size={row['size']} "
                             f"first4={row['first4']} name={row['name']}")
            else:
                lines.append(f"{i}. line={row['line_no']} frame={row['frame']} cycles={row['cycles']} "
                             f"helper={row['helper']} selector={row['selector']} ra={row['ra']} "
                             f"a0={row['a0']} index_out_of_range=true")
        blocks.append(("requests", lines))

    if "overlay_loads" in selected:
        lines = []
        for row in build_overlay_loads(events, units, windows):
            if row.get("kind") == "state_event":
                lines.append(_state_event_line(row))
                continue
            if row["flagged"] == "first_exec_before_load":
                lines.append(f"FLAGGED window={row['window']} first_exec_before_load "
                             f"first_exec_line={row['first_exec_line_no']} pc={row['pc']} "
                             f"ra={row['ra']} call_word={row['call_word']}")
            elif row["flagged"] in ("load_without_observed_entry", "replaced_before_entry",
                                    "interrupted_by_state_event"):
                lines.append(f"FLAGGED window={row['window']} {row['flagged']} "
                             f"chunk_line={row['chunk_line_no']} load_addr=0x{row['load_addr']:08x} "
                             f"payload_size={row['payload_size']} {_unit_label(row)} "
                             f"path={row['path']}")
            elif row["flagged"] == "stale_generation":
                lines.append(f"FLAGGED window={row['window']} stale_generation "
                             f"chunk_line={row['chunk_line_no']} "
                             f"first_exec_line={row['first_exec_line_no']} "
                             f"load_addr=0x{row['load_addr']:08x} payload_size={row['payload_size']} "
                             f"{_unit_label(row)} path={row['path']} "
                             f"pc={row['pc']} ra={row['ra']} call_word={row['call_word']}")
            else:
                prefix = ("FLAGGED attribution_mismatch "
                          if row["flagged"] == "attribution_mismatch" else "")
                lines.append(f"{prefix}window={row['window']} chunk_line={row['chunk_line_no']} "
                             f"first_exec_line={row['first_exec_line_no']} "
                             f"load_addr=0x{row['load_addr']:08x} payload_size={row['payload_size']} "
                             f"{_unit_label(row)} path={row['path']} "
                             f"pc={row['pc']} ra={row['ra']} call_word={row['call_word']} "
                             f"armed_by_load_addr={row['armed_by_load_addr']} "
                             f"armed_by_sectors={row['armed_by_sectors']}")
        blocks.append(("overlay_loads", lines))

    if "flush" in selected:
        lines = []
        for row in build_flush_events(events):
            if row["kind"] == "paired":
                lines.append(f"frame={row['frame']} cycles={row['cycles']} kind=paired "
                             f"ra={row['ra']} stub_line={row['stub_line_no']} "
                             f"bios_line={row['bios_line_no']} cycle_gap={row['cycle_gap']}")
            else:
                lines.append(f"line={row['line_no']} frame={row['frame']} cycles={row['cycles']} "
                             f"kind={row['kind']} ra={row['ra']}")
        blocks.append(("flush", lines))

    if "stage_entry" in selected:
        lines = []
        for row in build_stage_entry_checks(events):
            lines.append(f"line={row['line_no']} frame={row['frame']} cycles={row['cycles']} "
                         f"s1={row['s1']} slot_addr={row['slot_addr']} slot_word={row['slot_word']} "
                         f"v0={row['v0']} v0_matches_slot_word={row['v0_matches_slot_word']}")
        blocks.append(("stage_entry", lines))

    if "other" in selected:
        lines = []
        for ev in build_other_events(events):
            kv = " ".join(f"{k}={v}" for k, v in ev.fields.items())
            lines.append(f"line={ev.line_no} frame={ev.frame} cycles={ev.cycles} event={ev.name} {kv}")
        blocks.append(("other", lines))

    if "warp" in selected:
        lines = []
        warp_rows = build_warp_events(events)
        if not warp_rows:
            lines.append("(no stage-warp events in this log)")
        else:
            for row in warp_rows:
                if row["kind"] == "error":
                    lines.append(f"line={row['line_no']} frame={row['frame']} cycles={row['cycles']} "
                                 f"kind=error error={row['error']} value={row['value']}")
                elif row["kind"] == "fired":
                    lines.append(f"line={row['line_no']} frame={row['frame']} cycles={row['cycles']} "
                                 f"kind=fired stage={row['stage']} area={row['area']} "
                                 f"orig_stage={row['orig_stage']} orig_area={row['orig_area']}")
                else:
                    lines.append(f"line={row['line_no']} frame={row['frame']} cycles={row['cycles']} "
                                 f"kind={row['kind']} stage={row['stage']} area={row['area']}")
        blocks.append(("warp", lines))

    marks_rows = None
    if "marks" in selected or "stage_summary" in selected:
        marks_rows = build_marks(events, units, windows)

    if "marks" in selected:
        lines = []
        mark_rows_only = [r for r in marks_rows if r["kind"] == "mark"]
        if not mark_rows_only:
            lines.append("(no marks in this log)")
        else:
            for row in marks_rows:
                if row["kind"] == "state_event":
                    lines.append(_state_event_line(row))
                    continue
                res_parts = []
                for win in sorted(windows):
                    r = row["residency"].get(win)
                    if r is None:
                        res_parts.append(f"{win}=unknown")
                    elif r["unit_id"]:
                        res_parts.append(f"{win}={r['unit_id']}")
                    elif r.get("ambiguous_candidates"):
                        ids = ",".join(c[0] for c in r["ambiguous_candidates"])
                        res_parts.append(f"{win}=AMBIGUOUS({ids})")
                    else:
                        res_parts.append(f"{win}=unmatched")
                warp_note = " (reached by warp)" if row.get("via_warp") else ""
                lines.append(f"seq={row['seq']} line={row['line_no']} frame={row['frame']} "
                             f"cycles={row['cycles']} name={row['name']} {' '.join(res_parts)} "
                             f"s1={row['s1'] if row['s1'] is not None else 'unknown'}{warp_note}")
        blocks.append(("marks", lines))

    if "stage_summary" in selected:
        lines = []
        summary = build_stage_area_summary(marks_rows)
        if not summary:
            lines.append("(no stage-resident marks in this log)")
        else:
            for unit_id, names in summary:
                lines.append(f"{unit_id}: {', '.join(names)}")
        blocks.append(("stage_summary", lines))

    titles = dict(SECTIONS)
    out = []
    for i, (name, lines) in enumerate(blocks):
        if i > 0:
            out.append("")
        out.append(f"=== {titles[name]} ===")
        out.extend(lines)

    return "\n".join(out) + "\n"


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("log_path", type=Path)
    ap.add_argument("--requests", action="store_true", help="File requests section only")
    ap.add_argument("--overlay-loads", action="store_true", help="Overlay loads section only")
    ap.add_argument("--flush", action="store_true", help="Flush events section only")
    ap.add_argument("--stage-entry", action="store_true", help="Stage-entry hook checks section only")
    ap.add_argument("--other", action="store_true", help="SetDrawMode / exe-switch events section only")
    ap.add_argument("--warp", action="store_true", help="Stage-warp arm/cancel/fire/error events section only")
    ap.add_argument("--marks", action="store_true", help="Marks section only (GUI phase B)")
    ap.add_argument("--stage-summary", action="store_true",
                    help="Stage -> area summary section only (GUI phase B)")
    args = ap.parse_args(argv)

    selected = [name for name, _ in SECTIONS if getattr(args, name)]
    sections = selected if selected else None

    events = parse_log(args.log_path)
    sys.stdout.write(render(events, sections))
    return 0


if __name__ == "__main__":
    sys.exit(main())
