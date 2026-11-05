#!/usr/bin/env python3
"""Read-only US sound census: print counts, sizes and resource names, never payload bytes.

Run from the repository: .venv/bin/python tools/sound_census.py
Requires the local make-extract output; does not extract, build or write any files.
"""

from collections import Counter
import hashlib
from pathlib import Path, PureWindowsPath
import sys

import bootflow
import exeinfo
from mmlarc import walk_archive


ROOT = Path(__file__).resolve().parents[1]
KINDS = {5: "VAB", 8: "SEP", 7: "SEQ"}
BEGIN = "<!-- sound-census:expected -->\n```text\n"
END = "\n```\n<!-- sound-census:end -->"


def u16(data, offset):
    return int.from_bytes(data[offset:offset + 2], "little")


def name(path):
    result = PureWindowsPath(path).name
    if not result.isascii() or not result.isprintable():
        raise ValueError("invalid resource name")
    return result


def span(values):
    return f"{min(values)}..{max(values)}" if values else "none"


def ids(values):
    return ",".join(str(value) for value in sorted(values)) or "none"


def tally(counts):
    return ",".join(f"{key}:{counts[key]}" for key in sorted(counts)) or "none"


def score(data, start, end):
    """Walk one public-format score; retain counts and CC99 marker ticks only."""
    pos, running, ticks, peak = start, None, 0, 0
    events, controls, bends, active = Counter(), Counter(), Counter(), set()
    loop_ticks = {20: [], 30: []}

    def vlq():
        nonlocal pos
        value = 0
        for _ in range(4):
            if pos >= end:
                raise ValueError("truncated delta")
            byte = data[pos]
            pos += 1
            value = value * 128 + (byte & 127)
            if byte < 128:
                return value
        raise ValueError("oversized delta")

    while pos < end:
        ticks += vlq()
        status = data[pos]
        if status >= 128:
            pos += 1
        else:
            status = running
            events["running"] += 1
        if status == 255:
            meta = data[pos]
            pos += 1
            length = vlq()
            if meta != 47 or length or pos != end:
                raise ValueError("unexpected meta event")
            events["eot"] += 1
            continue
        if status is None or not 128 <= status < 240:
            raise ValueError("unexpected event")
        running = status
        kind, channel = status >> 4, status & 15
        length = 1 if kind in (12, 13) else 2
        args = data[pos:pos + length]
        if len(args) != length or any(value >= 128 for value in args):
            raise ValueError("invalid event arguments")
        pos += length
        events[kind] += 1
        if kind == 9:
            key = (channel, args[0])
            if args[1]:
                active.add(key)
            else:
                events["zero_off"] += 1
                active.discard(key)
            peak = max(peak, len(active))
        elif kind == 11:
            controls[tuple(args)] += 1
            if args[0] == 99 and args[1] in loop_ticks:
                loop_ticks[args[1]].append(ticks)
        elif kind == 14:
            bends[args[0] | args[1] << 7] += 1
    if pos != end or events["eot"] != 1:
        raise ValueError("invalid score extent")
    return events, controls, bends, peak, ticks, loop_ticks


def census(root=ROOT):
    archives = sorted((root / "extract/us/disc/CDDATA/DAT").glob("*.BIN"))
    if not archives:
        raise ValueError("missing archives")
    rows, heads, bodies, physical = [], [], [], []
    identities, by_path = {5: set(), 8: set()}, {}
    modes, filters, events, controls, bends = (Counter() for _ in range(5))
    resolutions, samples, versions, zero_modulation, peaks = [], 0, set(), 0, []
    program_counts, sample_counts = [], []
    flags, logical_ends, dma_ends = Counter(), [], []
    tone_samples_in_range = sample_layouts_valid = entry0_zero = 0
    bank_details, sequence_details, data_slots, destinations = {}, {}, Counter(), Counter()
    restricted, oversized, loaded = [], [], {}
    for archive in archives:
        chunks = walk_archive(archive.read_bytes())
        loaded[archive.name] = chunks
        for chunk in chunks:
            h, payload = chunk.header, chunk.payload
            if h.type not in KINDS:
                continue
            rows.append((h.type, archive.name, h.path, h.size))
            if h.type == 5:
                programs = u16(payload, 18)
                head = 0xA20 + 0x200 * programs
                body = h.size - head
                offset = (head + 2047) // 2048 * 2048
                padded_body = (body + 2047) // 2048 * 2048
                if (body < 0 or len(payload) != offset + padded_body
                        or any(payload[head:offset]) or any(payload[offset + body:])
                        or int.from_bytes(payload[12:16], "little") != h.size
                        or h.unknown_fields[2] != head):
                    raise ValueError("invalid bank extent")
                vb = payload[offset:offset + body]
                digest = hashlib.sha256(payload[:head] + vb).digest()
                identities[5].add(digest)
                by_path.setdefault((h.type, h.path), set()).add(digest)
                program_counts.append(programs)
                sample_count = u16(payload, 22)
                sample_counts.append(sample_count)
                spu_base = h.unknown_fields[1]
                logical_ends.append(spu_base + body)
                dma_ends.append(spu_base + (body + 63) // 64 * 64)
                heads.append(head)
                bodies.append(body)
                versions.add(int.from_bytes(payload[4:8], "little"))
                table = 0x820 + programs * 0x200
                sizes = [u16(payload, table + 2 * i) * 8 for i in range(256)]
                if sum(sizes) != body or any(size % 16 for size in sizes):
                    raise ValueError("invalid sample sizes")
                samples += sum(bool(size) for size in sizes)
                nonzero_indices = {i for i, size in enumerate(sizes) if size}
                sample_layouts_valid += nonzero_indices == set(range(1, sample_count + 1))
                entry0_zero += sizes[0] == 0
                filters.update(byte >> 4 for byte in vb[::16])
                flags.update(vb[1::16])
                local_modes, fine_tuned = Counter(), 0
                for program in range(programs):
                    for tone in range(payload[32 + program * 16]):
                        base = 0x820 + program * 0x200 + tone * 32
                        modes[payload[base + 1]] += 1
                        local_modes[payload[base + 1]] += 1
                        fine_tuned += payload[base + 5] != 0
                        zero_modulation += not any(payload[base + 8:base + 12])
                        tone_samples_in_range += 1 <= u16(payload, base + 22) <= sample_count
                bank_details[(archive.name, chunk.offset)] = [
                    f"    bank_slot={h.param} head={head} padded_head={offset} body_bytes={body} "
                    f"vb_offset={chunk.offset + 0x800 + offset:#x} spu_base={spu_base:#x}",
                    f"    programs={programs} sample_count={sample_count} active_tones={sum(local_modes.values())} "
                    f"tone_modes={tally(local_modes)} fine_tuned_tones={fine_tuned}"]
                if head > 0x1820:
                    oversized.append(f"oversized {archive.name} chunk={chunk.offset:#x} "
                                     f"name={name(h.path)} head={head:#x} slot={h.param} spu_base={spu_base:#x}")
            elif h.type == 8:
                data_slots[h.param] += 1
                destinations[(h.param, h.unknown_fields[2])] += 1
                data = payload[:h.size]
                digest = hashlib.sha256(data).digest()
                identities[8].add(digest)
                by_path.setdefault((h.type, h.path), set()).add(digest)
                pos, count = 6, 0
                details = []
                while pos < len(data):
                    end = pos + 13 + int.from_bytes(data[pos + 9:pos + 13], "big")
                    if pos + 13 > len(data) or not pos + 13 < end <= len(data):
                        raise ValueError("invalid SEP extent")
                    resolution = int.from_bytes(data[pos + 2:pos + 4], "big")
                    tempo = int.from_bytes(data[pos + 4:pos + 7], "big")
                    if not resolution or not tempo:
                        raise ValueError("invalid score timing")
                    resolutions.append(resolution)
                    e, c, b, peak, ticks, loop_ticks = score(data, pos + 13, end)
                    details.append(
                        f"    sequence={count} ticks={ticks} resolution={resolution} tempo={tempo} "
                        f"events={sum(n for kind, n in e.items() if isinstance(kind, int)) + e['eot']} "
                        f"notes={e[9] - e['zero_off']} zero_offs={e['zero_off']} programs={e[12]} "
                        f"bends={e[14]} bend_values={ids(b)} controls={e[11]} "
                        f"controller_ids={ids({controller for controller, _ in c})} "
                        f"cc99={sum(n for (controller, _), n in c.items() if controller == 99)} "
                        f"cc99_start_ticks={ids(loop_ticks[20])} cc99_end_ticks={ids(loop_ticks[30])} "
                        f"EOT={e['eot']}")
                    events.update(e)
                    controls.update(c)
                    bends.update(b)
                    peaks.append(peak)
                    pos, count = end, count + 1
                sequence_details[(archive.name, chunk.offset)] = details
                physical.append(count)
                if count != h.unknown_fields[1]:
                    restricted.append(f"restricted {archive.name} requested={h.unknown_fields[1]} "
                                      f"physical={count}")
    lines = [f"archives={len(archives)}"]
    for kind, label in KINDS.items():
        selected = [row for row in rows if row[0] == kind]
        lines.append(f"{label} occurrences={len(selected)} archives={len({r[1] for r in selected})} "
                     f"paths={len({r[2] for r in selected})} bytes={span([r[3] for r in selected])}")
    lines += [f"VAB head_bytes={span(heads)} body_bytes={span(bodies)}",
              f"canonical VAB={len(identities[5])} SEP={len(identities[8])} "
              f"paths_with_multiple_contents={sum(len(v) > 1 for v in by_path.values())}",
              f"VAB programs={span(program_counts)} sample_count={span(sample_counts)} version={span(versions)}",
              f"VAB active_tones={sum(modes.values())} "
              f"normal_tones={modes[0]} reverb_tones={modes[4]} zero_modulation_tones={zero_modulation}",
              f"tone_samples_in_bank_range={tone_samples_in_range} "
              f"outside={sum(modes.values()) - tone_samples_in_range}",
              f"samples={samples} ADPCM_filters={len(filters)}",
              f"sample_entries_at_1..count={sample_layouts_valid} entry0_zero={entry0_zero}",
              f"max_end={max(logical_ends):#x} max_dma_end={max(dma_ends):#x} "
              f"logical_banks_in_ram={sum(end <= 0x80000 for end in logical_ends)} "
              f"dma_banks_in_ram={sum(end <= 0x80000 for end in dma_ends)}",
              f"ADPCM_filter_ids={ids(filters)} flag_values={ids(flags)}",
              f"ADPCM_loop_flags start_blocks={sum(n for value, n in flags.items() if value & 4)} "
              f"repeat_blocks={sum(n for value, n in flags.items() if value & 2)} "
              f"end_blocks={sum(n for value, n in flags.items() if value & 1)}",
              f"SEP sequences={len(resolutions)} per_container={span(physical)} "
              f"open_equal={len(physical) - len(restricted)} open_differ={len(restricted)}",
              f"SEP data_slots={tally(data_slots)}",
              "SEP destinations=" + ",".join(f"{slot}@{offset:#x}:{destinations[(slot, offset)]}"
                                             for slot, offset in sorted(destinations)),
              f"score resolution={span(resolutions)} note_messages={events[9]} zero_offs={events['zero_off']} "
              f"programs={events[12]} bends={events[14]} controls={events[11]}",
              f"score running_status={events['running']} EOT={events['eot']} "
              f"peak_pairs={max(peaks)} sequences_at_peak={peaks.count(max(peaks))}",
              f"bends center={bends[8192]} noncenter={sum(bends.values()) - bends[8192]} "
              f"distinct={len(bends)}",
              f"bends span={span(bends)}",
              f"controllers={ids({controller for controller, _ in controls})}",
              f"cc6_values={ids({value for controller, value in controls if controller == 6})}",
              f"loop_controls starts={controls[(99, 20)]} ends={controls[(99, 30)]} "
              f"infinite_counts={controls[(6, 127)]}"]
    lines.extend(restricted)
    lines.extend(oversized)
    raw = (root / "extract/us/disc/ROCK_NEO.EXE").read_bytes()
    entries = bootflow.read_file_table(exeinfo.parse_header(raw), raw)
    names = bootflow.parse_disc_xml(root / "extract/us/disc.xml")
    lines.append(f"file_table_entries={len(entries)}")
    for index in (0x19, 0x1D, 0x26):
        entry = entries[index]
        archive_name = name(names[entry.lba])
        lines.append(f"file {index:#x} {archive_name} LBA={entry.lba} bytes={entry.size}")
        for chunk in loaded[archive_name]:
            if chunk.header.type in KINDS:
                lines.append(f"  {KINDS[chunk.header.type]} chunk={chunk.offset:#x} "
                             f"name={name(chunk.header.path)} bytes={chunk.header.size}")
                if chunk.header.type == 5:
                    lines.extend(bank_details[(archive_name, chunk.offset)])
                elif chunk.header.type == 8:
                    h = chunk.header
                    lines.append(f"    data_slot={h.param} offset={h.unknown_fields[2]:#x} "
                                 f"open_count={h.unknown_fields[1]}")
                    lines.extend(sequence_details[(archive_name, chunk.offset)])
    return lines


def main(argv=None):
    argv = sys.argv[1:] if argv is None else argv
    if argv not in ([], ["--check"]):
        print("usage: .venv/bin/python tools/sound_census.py [--check]", file=sys.stderr)
        return 2
    try:
        lines = census()
        if argv:
            doc = (ROOT / "docs/sound-d9-study.md").read_text()
            expected = doc.split(BEGIN, 1)[1].split(END, 1)[0].splitlines()
            if lines != expected:
                print("sound-census: metadata differs from docs/sound-d9-study.md", file=sys.stderr)
                return 1
            print("sound-census: metadata matches docs/sound-d9-study.md")
            return 0
    except (OSError, ValueError, IndexError, KeyError, TypeError):
        print("sound-census: missing or invalid local US inputs", file=sys.stderr)
        return 2
    print("\n".join(lines))
    return 0


if __name__ == "__main__":
    sys.exit(main())
