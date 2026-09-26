#!/usr/bin/env python3
"""Parses a tools/trace/loader.lua log (tab-separated `frame cycles event key=value ...` lines,
see tools/trace/README.md) and prints, in order: (a) file requests with the name resolved from LBA
via `extract/us/disc.xml`, (b) overlay loads with their matched unit (`config/overlays.us.yaml`) and
first-exec evidence, (c) flush events (Psy-Q stub + direct BIOS, de-duplicated), (d) stage-entry hook
checks, (e) SetDrawMode / exe-switch events. Never touches game bytes -- only what the log already
recorded (addresses, sizes, counts, printable path strings).

Usage:
  trace_report.py path/to/loader.log
"""
import argparse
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


def build_overlay_loads(events: list, units: dict, windows: dict) -> list:
    """Generation-keyed, latest-load-wins pairing (review r2 #3). `loader.lua` keeps exactly ONE
    pending "armed" slot per window, not a queue: a second qualifying chunk landing while the first is
    still unconsumed overwrites that slot outright (review #2's own re-arm logic). The old FIFO model
    here modeled a queue Lua never actually has, so for load A -> load B -> entry B it either silently
    reported A as entered (same-size case) or wrongly flagged a valid B entry (different-size case).
    Both `archive_chunk` and `overlay_first_exec` events now carry an explicit `generation` field
    (`tools/trace/loader.lua`) identifying which load a first-exec is really for; this pairs on that id
    directly instead of re-deriving order from log position.

    A pending generation superseded by a newer qualifying chunk before its own first-exec arrives is
    reported as `replaced_before_entry` (same-size or different-size replacement alike -- it never got
    a real entry point, and Lua itself already overwrote its `armed_by_*` state). A first-exec whose
    `generation` doesn't resolve to any known chunk record at all is `first_exec_before_load`. One
    whose generation *is* known but is no longer the window's current pending chunk -- i.e. it was
    already superseded by a later load before this first-exec arrived -- is `stale_generation` (review
    r3 #1): `by_key` is kept as an append-only history (never pruned) precisely so this case can be
    told apart from "no such generation was ever loaded" instead of being silently accepted the way a
    plain `.pop()` lookup would; a stale-generation first-exec is reported but does not consume the
    window's actual current pending generation. Anything still pending at end-of-log is
    `load_without_observed_entry`."""
    current = {name: None for name in windows}  # window -> pending chunk dict, or None
    by_key = {}  # (window, generation) -> chunk dict, kept even once superseded/consumed (review r3 #1)
    rows = []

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
                rows.append(unmatched_row(superseded, "replaced_before_entry"))
            current[win] = chunk
        elif ev.name == "overlay_first_exec":
            win = ev.get("window")
            gen_field = ev.get("generation")
            gen = int(gen_field) if gen_field not in (None, "nil") else None
            chunk = by_key.get((win, gen)) if gen is not None else None
            if chunk is None:
                rows.append({
                    "window": win, "flagged": "first_exec_before_load",
                    "first_exec_line_no": ev.line_no, "pc": ev.get("pc"), "ra": ev.get("ra"),
                    "call_word": ev.get("call_word"),
                })
                continue
            if current[win] is not chunk:
                # This generation was real, but a later load already superseded it (its own
                # replaced_before_entry row already reported that) -- review r3 #1: it must not be
                # accepted as a valid entry, and must not consume the window's actual current chunk.
                rows.append({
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
            rows.append({
                "window": win, "flagged": None if attribution_ok else "attribution_mismatch",
                "chunk_line_no": chunk["chunk_line_no"], "first_exec_line_no": ev.line_no,
                "load_addr": chunk["load_addr"], "payload_size": chunk["payload_size"],
                "unit_id": chunk["unit_id"], "unit_kind": chunk["unit_kind"],
                "ambiguous_candidates": chunk["ambiguous_candidates"], "path": chunk["path"],
                "pc": ev.get("pc"), "ra": ev.get("ra"), "call_word": ev.get("call_word"),
                "armed_by_load_addr": armed_load_addr, "armed_by_sectors": armed_sectors,
            })
            current[win] = None

    for chunk in current.values():
        if chunk is not None:
            rows.append(unmatched_row(chunk, "load_without_observed_entry"))

    return rows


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


def render(events: list) -> str:
    offs_to_name = parse_disc_xml(DISC_XML_PATH) if DISC_XML_PATH.exists() else {}
    units = load_overlay_units(OVERLAYS_YAML_PATH) if OVERLAYS_YAML_PATH.exists() else {}
    windows = overlay_windows()

    out = []
    out.append("=== File requests (in log order) ===")
    for i, row in enumerate(build_file_requests(events, offs_to_name), 1):
        if row["resolved"]:
            out.append(f"{i}. line={row['line_no']} frame={row['frame']} cycles={row['cycles']} "
                       f"helper={row['helper']} selector={row['selector']} ra={row['ra']} "
                       f"index={row['index']} lba={row['lba']} size={row['size']} "
                       f"first4={row['first4']} name={row['name']}")
        else:
            out.append(f"{i}. line={row['line_no']} frame={row['frame']} cycles={row['cycles']} "
                       f"helper={row['helper']} selector={row['selector']} ra={row['ra']} "
                       f"a0={row['a0']} index_out_of_range=true")

    out.append("")
    out.append("=== Overlay loads (in log order) ===")
    for row in build_overlay_loads(events, units, windows):
        def unit_label(row):
            if row["unit_id"]:
                return f"unit={row['unit_id']} kind={row['unit_kind']}"
            if row.get("ambiguous_candidates"):
                ids = ",".join(c[0] for c in row["ambiguous_candidates"])
                return f"unit=AMBIGUOUS({ids})"
            return "unit=(no config/overlays.us.yaml match)"

        if row["flagged"] == "first_exec_before_load":
            out.append(f"FLAGGED window={row['window']} first_exec_before_load "
                       f"first_exec_line={row['first_exec_line_no']} pc={row['pc']} ra={row['ra']} "
                       f"call_word={row['call_word']}")
        elif row["flagged"] in ("load_without_observed_entry", "replaced_before_entry"):
            out.append(f"FLAGGED window={row['window']} {row['flagged']} "
                       f"chunk_line={row['chunk_line_no']} load_addr=0x{row['load_addr']:08x} "
                       f"payload_size={row['payload_size']} {unit_label(row)} path={row['path']}")
        elif row["flagged"] == "stale_generation":
            out.append(f"FLAGGED window={row['window']} stale_generation "
                       f"chunk_line={row['chunk_line_no']} first_exec_line={row['first_exec_line_no']} "
                       f"load_addr=0x{row['load_addr']:08x} payload_size={row['payload_size']} "
                       f"{unit_label(row)} path={row['path']} "
                       f"pc={row['pc']} ra={row['ra']} call_word={row['call_word']}")
        else:
            prefix = "FLAGGED attribution_mismatch " if row["flagged"] == "attribution_mismatch" else ""
            out.append(f"{prefix}window={row['window']} chunk_line={row['chunk_line_no']} "
                       f"first_exec_line={row['first_exec_line_no']} "
                       f"load_addr=0x{row['load_addr']:08x} payload_size={row['payload_size']} "
                       f"{unit_label(row)} path={row['path']} "
                       f"pc={row['pc']} ra={row['ra']} call_word={row['call_word']} "
                       f"armed_by_load_addr={row['armed_by_load_addr']} "
                       f"armed_by_sectors={row['armed_by_sectors']}")

    out.append("")
    out.append("=== Flush events (stub + direct BIOS A0, paired where the bound/next-event/ra "
               "checks agree) ===")
    for row in build_flush_events(events):
        if row["kind"] == "paired":
            out.append(f"frame={row['frame']} cycles={row['cycles']} kind=paired ra={row['ra']} "
                       f"stub_line={row['stub_line_no']} bios_line={row['bios_line_no']} "
                       f"cycle_gap={row['cycle_gap']}")
        else:
            out.append(f"line={row['line_no']} frame={row['frame']} cycles={row['cycles']} "
                       f"kind={row['kind']} ra={row['ra']}")

    out.append("")
    out.append("=== Stage-entry hook checks (0x8001f328) ===")
    for row in build_stage_entry_checks(events):
        out.append(f"line={row['line_no']} frame={row['frame']} cycles={row['cycles']} "
                   f"s1={row['s1']} slot_addr={row['slot_addr']} slot_word={row['slot_word']} "
                   f"v0={row['v0']} v0_matches_slot_word={row['v0_matches_slot_word']}")

    out.append("")
    out.append("=== SetDrawMode / exe-switch events (in log order) ===")
    for ev in build_other_events(events):
        kv = " ".join(f"{k}={v}" for k, v in ev.fields.items())
        out.append(f"line={ev.line_no} frame={ev.frame} cycles={ev.cycles} event={ev.name} {kv}")

    return "\n".join(out) + "\n"


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("log_path", type=Path)
    args = ap.parse_args(argv)

    events = parse_log(args.log_path)
    sys.stdout.write(render(events))
    return 0


if __name__ == "__main__":
    sys.exit(main())
