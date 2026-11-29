#!/usr/bin/env python3
"""Regenerate the NTSC-U R4a clock table and fit from cold-boot, replay and native traces."""

import argparse
from bisect import bisect_right
from collections import defaultdict
from dataclasses import dataclass
from pathlib import Path
import re
from statistics import median

from r4_eon_history import native_records
from r4_kon_gap import PERIOD, Store, parse as parse_stores

ATTRS = ("start", "pitch", "adsr1", "adsr2", "vl", "vr")
KEY = re.compile(r"^spu-key: sample=(\d+) voice=(\d+) " + " ".join(
    f"{name}=(\\d+)" for name in ATTRS) + "$", re.M)
CLOCK = re.compile(r"^r4-subtick: (\S+) (\d+) (\d+)(?: (\d+))?(?: (\d+))?$")
CLOCK_FIELDS = dict.fromkeys(("vblank", "tick", "sweep", "history", "dirty", "flush"), 0)
CLOCK_FIELDS.update({"off-low": 1, "off-high": 1, "attribute": 2})
FULL, VOLUME = 0x60093, 3
NATIVE_EPOCH = 583  # Native sample at vblank 1 in the control run.
WINDOWS = ((14899, 15779), (319, 1199), (13371, 14251))


def one(values, label):
    values = list(values)
    if len(values) != 1:
        raise ValueError(f"{label}: expected one record; found {len(values)}")
    return values[0]


@dataclass(frozen=True)
class ReduxGroup:
    frame: int
    kon: Store
    voices: dict


@dataclass(frozen=True)
class FitGroup:
    cycles: int
    sample: int
    notes: int
    volume: int
    entry: int


@dataclass(frozen=True)
class Errors:
    bias: int | float
    worst: int
    total: int


class ReduxCapture:
    def __init__(self, text):
        self.stores, keys = parse_stores(text)
        self.epoch = self.stores[0].cycle - self.stores[0].sample * PERIOD - self.stores[0].phase
        self.voices = defaultdict(dict)
        for sample, voice, *attrs in (map(int, m.groups()) for m in KEY.finditer(text)):
            self.voices[sample][voice] = tuple(attrs)
        if sum(map(len, self.voices.values())) != len(keys):
            raise ValueError("missing or duplicate Redux voice attributes")
        self.clocks = defaultdict(lambda: defaultdict(list))
        for line in text.splitlines():
            if not line.startswith("r4-subtick:"):
                continue
            m = CLOCK.fullmatch(line.rstrip())
            if not m or m[1] not in CLOCK_FIELDS:
                raise ValueError(f"malformed clock record: {line}")
            fields = [int(arg) for arg in m.groups()[3:] if arg is not None]
            if len(fields) != CLOCK_FIELDS[m[1]]:
                raise ValueError(f"wrong clock record width: {line}")
            self.clocks[int(m[2])][m[1]].append((int(m[3]), *fields))
        self.frames = sorted(frame for frame, clock in self.clocks.items() if clock["vblank"])
        self.starts = [self.clock(frame, "vblank")[0] for frame in self.frames]
        if not self.starts or any(a >= b for a, b in zip(self.starts, self.starts[1:])):
            raise ValueError("missing or out-of-order vblank clocks")

    def clock(self, frame, kind):
        return one(self.clocks[frame][kind], f"vblank {frame} {kind}")

    def groups(self, window):
        groups = []
        for store in self.stores:
            if store.reg not in (0xd88, 0xd8a) or not store.value:
                continue
            index = bisect_right(self.starts, store.cycle) - 1
            if index < 0 or not window[0] <= self.frames[index] <= window[1]:
                continue
            first_voice = 0 if store.reg == 0xd88 else 16
            voices = {first_voice + bit: self.voices[store.sample].get(first_voice + bit)
                      for bit in range(16) if store.value & (1 << bit)}
            if None in voices.values():
                raise ValueError(f"KON {store.sample}: missing voice attributes")
            groups.append(ReduxGroup(self.frames[index], store, voices))
        return groups

    def store_cell(self, frame, cycle, sequenced=True):
        start, = self.clock(frame, "vblank")
        entry = cycle - self.clock(frame, "tick")[0] if sequenced else None
        offset = (cycle - self.epoch) // PERIOD - (start - self.epoch) // PERIOD
        return cycle - start, entry, offset

    def eon(self, frame, reg, after):
        end, = self.clock(frame + 1, "vblank")
        return one((s.cycle for s in self.stores if s.reg == reg and after < s.cycle < end),
                   f"vblank {frame} EON {reg:#x}")


def match_voices(source, target):
    if len(source) != len(target):
        raise ValueError("different note counts in paired groups")
    unused = set(target)
    paired = {}
    for voice, attrs in sorted(source.items()):
        matches = {v for v in unused if target[v] == attrs}
        # A chord can have identical notes on different voices. Keep the
        # matching slot when available, otherwise require a unique match.
        other = voice if voice in matches else one(matches, f"voice {voice} with attributes {attrs}")
        unused.remove(other)
        paired[voice] = other
    return paired


def native_groups(records, window):
    groups = defaultdict(dict)
    flushes = defaultdict(list)
    eon = defaultdict(list)
    for kind, data in records:
        sample, frame, tick = (data[k] for k in ("sample", "vblank", "tick"))
        if not window[0] <= frame <= window[1]:
            continue
        if kind == "key":
            groups[frame, sample, tick][data["voice"]] = tuple(data[k] for k in ATTRS)
        elif kind == "flush":
            flushes[frame, tick].append(data)
        elif kind == "store" and data["reg"] == 0x198:
            eon[frame, tick].append(sample)
    return sorted(groups.items()), flushes, eon


def path_costs(replay, groups):
    starts, deltas = defaultdict(set), defaultdict(set)
    counts = []
    for group in groups:
        frame = group.frame
        sweep, = replay.clock(frame, "sweep")
        history, = replay.clock(frame, "history")
        dirty, = replay.clock(frame, "dirty")
        flush, = replay.clock(frame, "flush")
        calls = replay.clocks[frame]["attribute"]
        if not calls or not sweep < history < dirty < calls[0][0] <= calls[-1][0] < flush:
            raise ValueError(f"vblank {frame}: incomplete attribute path")
        masks = [mask for _, _, mask in calls]
        if set(masks) - {FULL, VOLUME} or masks.count(FULL) != len(group.voices):
            raise ValueError(f"vblank {frame}: path masks disagree with KON")
        counts.append(masks.count(VOLUME))
        if VOLUME not in masks:
            cycle, slot, _ = calls[0]
            starts[slot].add(cycle - dirty)
        for (a_cycle, a_slot, a_mask), (b_cycle, b_slot, b_mask) in zip(calls, calls[1:]):
            if a_mask == b_mask and b_slot == a_slot + 1:
                deltas[a_mask].add(b_cycle - a_cycle)
    if len(starts) < 2:
        raise ValueError("need full-only paths starting on different slots")
    (first_slot, first), *later = [
        (slot, one(starts[slot], f"first full-call offset on slot {slot}")) for slot in sorted(starts)
    ]
    scan = one({(cost - first) // (slot - first_slot) for slot, cost in later}, "slot-scan cost")
    if any(cost - first != (slot - first_slot) * scan for slot, cost in later):
        raise ValueError("inconsistent clean-slot cost")
    full_gap = one(deltas[FULL], "full-call spacing")
    volume_gap = one(deltas[VOLUME], "volume-call spacing")
    return counts, (scan, full_gap, volume_gap)


def fit(groups, full_cost, volume_cost):
    """Each group gets one fit vote and each note gets one error vote."""
    residuals = [g.cycles - g.entry - full_cost * g.notes - volume_cost * g.volume for g in groups]
    errors = []
    for i, (g, residual) in enumerate(zip(groups, residuals)):
        bias = median(residuals[:i] + residuals[i + 1:])
        prediction = (g.cycles - residual + bias + PERIOD // 2) // PERIOD
        errors.extend([abs(int(prediction) - g.sample)] * g.notes)
    return Errors(median(residuals), max(errors), sum(errors))


def models(groups, direct, full_cost, volume_cost):
    entry = one({g.entry for g in groups}, "entry offset")
    no_entry = [FitGroup(g.cycles, g.sample, g.notes, g.volume, 0) for g in groups]
    candidates = (
        ("One constant", fit(no_entry, 0, 0), "{bias:,g} cycles from vblank", "Offset fitted here"),
        ("Entry plus full attributes", fit(groups, full_cost, 0),
         f"{entry:,} + {{bias:,g}} + {full_cost:,} × new notes",
         "Entry and intercept fitted here, attribute cost from retail path"),
        ("Entry plus full and volume attributes", fit(groups, full_cost, volume_cost),
         f"{entry:,} + {{bias:,g}} + {full_cost:,} × new notes + {volume_cost:,} × volume-only slots",
         "Entry and intercept fitted here, attribute costs from retail path"),
    )
    notes = sum(g.notes for g in groups)
    all_notes = notes + len(direct)
    print(f"| KON model | Fit with all jingle groups | {notes} jingle max / mean absolute samples | "
          f"All {all_notes} max / mean absolute samples | Per-title data |")
    print("|---|---|---:|---:|---|")
    for title, error, formula, basis in candidates:
        total = error.total + sum(direct)
        print(f"| {title} | {formula.format(bias=error.bias)} | {error.worst} / {error.total / notes:.2f} | "
              f"{max(error.worst, *direct)} / {total / all_notes:.2f} | {basis} |")
        yield f"{title}: {error.total}/{notes} jingle; {total}/{all_notes} overall"


def cell(values):
    return "/".join("–" if v is None else str(v).replace("-", "−") for v in values)


def reproduce(live_text, replay_text, native_text):
    live, replay = ReduxCapture(live_text), ReduxCapture(replay_text)
    live_keys, replay_keys = live.groups(WINDOWS[0]), replay.groups(WINDOWS[1])
    native_keys, flushes, native_eon = native_groups(native_records(native_text), WINDOWS[2])
    if len(live_keys) != len(replay_keys) or len(live_keys) != len(native_keys):
        raise ValueError(f"group counts differ: {len(live_keys)} live, {len(replay_keys)} replay, {len(native_keys)} native")
    jingle = [g for g in replay_keys if g.kon.reg == 0xd88]
    volume_counts, (scan, full_gap, volume_gap) = path_costs(replay, jingle)
    volume_counts = dict(zip((g.frame for g in jingle), volume_counts))
    groups, direct, rows = [], [], []
    for current, saved, ((frame, sample, tick), voices) in zip(live_keys, replay_keys, native_keys):
        vb, kon = current.frame, current.kon
        if vb - saved.frame != WINDOWS[0][0] - WINDOWS[1][0] or vb - frame != WINDOWS[0][0] - WINDOWS[2][0]:
            raise ValueError(f"vblank {vb}: cold-boot, replay and native groups are out of alignment")
        if current.voices != saved.voices or kon.reg != saved.kon.reg:
            raise ValueError(f"vblank {vb}: replay disagrees with cold-boot key attributes")
        paired = match_voices(current.voices, voices)
        sequenced = kon.reg == 0xd88
        on = live.store_cell(vb, kon.cycle, sequenced)
        native_on = sample - (NATIVE_EPOCH + (frame - 1) * 735)
        if sequenced:
            off = live.store_cell(vb, live.clock(vb, "off-low")[0])
            off_high = live.store_cell(vb, live.clock(vb, "off-high")[0])
            eon = live.store_cell(vb, live.eon(vb, 0xd98, kon.cycle))
            eon_high = live.store_cell(vb, live.eon(vb, 0xd9a, kon.cycle))
            if off_high[0] - off[0] != 3 or off_high[2] != off[2]:
                raise ValueError(f"vblank {vb}: KOFF halves differ from the documented spacing")
            if eon_high[0] - eon[0] != 7 or eon_high[2] != eon[2]:
                raise ValueError(f"vblank {vb}: EON halves differ from the documented spacing")
            flush = one(flushes[frame, tick], f"native vblank {frame} flush")
            native_off = flush["sample"] - sample + native_on if flush["off"] else None
            native_send = one(native_eon[frame, tick], f"native vblank {frame} EON") - sample + native_on
            groups.append(FitGroup(on[0], on[2], len(voices), volume_counts[saved.frame], on[0] - on[1]))
            off_cell, eon_cell = cell(off), cell(eon)
            difference = (on[2] - native_on, None if native_off is None else off[2] - native_off,
                          eon[2] - native_send)
        else:
            next_tick, = live.clock(vb + 1, "tick")
            off_cell = "–"
            eon_cell = "+1V " + cell(live.store_cell(vb + 1, live.eon(vb + 1, 0xd9a, next_tick)))
            native_off = native_send = None
            difference = (on[2] - native_on, None, None)
            direct.extend([abs(difference[0])] * len(voices))
        for src, dst in paired.items():
            rows.append(f"| {vb} | {src} → {dst} | {cell(on)} | {off_cell} | {eon_cell} | "
                        f"{cell((native_on, native_off, native_send))} | {cell(difference)} |")
    if (sum(g.notes for g in groups), len(direct)) != (38, 6):
        raise ValueError("expected 38 sequenced notes and six direct tones")
    print("| Redux vblank | Voice Redux → native | Redux KON | Redux KOFF | Redux EON | Native samples | Difference |")
    print("|---:|:---:|---:|---:|---:|---:|---:|")
    print("\n".join(rows))
    print(f"\nReplay: {len(jingle)} jingle groups; clean slots {scan} cycles; "
          f"adjacent full/volume calls {full_gap}/{volume_gap} cycles.\n")
    totals = list(models(groups, direct, full_gap - scan, volume_gap - scan))
    print("\n" + "\n".join(totals))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("live", type=Path, help="cold-boot Redux --log")
    parser.add_argument("replay", type=Path, help="saved-state interpreter Redux --log")
    parser.add_argument("native", type=Path, help="native control log with MML_R4_EON_TRACE=1")
    args = parser.parse_args()
    try:
        reproduce(args.live.read_text(), args.replay.read_text(), args.native.read_text())
    except (OSError, ValueError) as exc:
        parser.exit(1, f"r4_subtick_fit: {exc}\n")


if __name__ == "__main__":
    main()
