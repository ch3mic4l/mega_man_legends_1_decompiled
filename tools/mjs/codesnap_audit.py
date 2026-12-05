#!/usr/bin/env python3
"""Home-only resource census; report sizes, offsets, symbol names and window counts, never payload bytes.

Headerless pictures: the byte-position test. In code and in tables of words or records a byte's value depends on
its place in the 4-byte word; in packed 4/8-bit pixels it does not. For each 4096-byte window (aligned to the section
start; the gap windows below) the test takes the mutual information between byte value and position, divided by the
byte entropy, and flags
  `bytes`     < 0.07  position mod 4 (4/8-bit pixels; packed sound and text also look like this), or
  `halfwords` < 0.03  position mod 4 given position mod 2 (16-bit pixels).
Headerless sound: `ADPCM`, 16-byte frames at one of four phases, >= 98% with a valid filter, shift and flag byte and
at least half with a non-empty body.
Windows of one repeated byte carry no information and are skipped. Then the gaps (m7-toolcarry8): a window at every half
step (offset 4096k + 2048) and one ending at the section's end, tested where they overlap no flagged window and neither
half is one repeated byte. So a headerless run of 6,143 bytes or more holds a whole window that is tested (or overlaps
a flagged one), and so does a run of 4,096 or more that ends its section, both subject to the two exclusions (a window
of one repeated byte, a gap window with a half of one repeated byte, are skipped). A run of 4,096 to 6,142 bytes has no
alignment-independent guarantee: it is tested only where its offset puts a whole window inside it. A run under 4,096
bytes, and every section under 4,096 bytes, cannot hold a whole tested window and gets no headerless test (headers are
still found). Controls count the aligned windows only. Candidates
need a look at their symbols: byte tables and strings are flagged too. `controls` measures the recall on the LOGO
pictures (TIM headers skipped) and the disc's own textures and VABs, and the false alarms on `.text`.
"""
import argparse
from collections import Counter
import json
import math
from pathlib import Path
import struct
import sys

from elftools.elf.elffile import ELFFile
import codesnap

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
import mmlarc  # noqa: E402


WINDOW = 4096
BYTES, HALFWORDS = .07, .03


def entropy(data):
    return -sum(n / len(data) * math.log2(n / len(data)) for n in Counter(data).values())


def adpcm(window):
    """Is the window a run of SPU ADPCM frames (shift/filter byte, flag byte, 14 bytes of samples)?"""
    for phase in (0, 4, 8, 12):
        frames = range(phase, len(window) - 15, 16)
        valid = sum(window[f] >> 4 <= 4 and window[f] & 15 <= 12 and window[f + 1] <= 7 for f in frames)
        if valid >= .98 * len(frames):
            live = sum(14 - window.count(0, f + 2, f + 16) >= 7 for f in frames)
            if live >= .5 * len(frames):
                return True
    return False


def kinds(window):
    """The resource encodings a window looks like."""
    total = entropy(window)
    if not total:
        return []
    by4 = sum(entropy(window[i::4]) for i in range(4)) / 4
    by2 = sum(entropy(window[i::2]) for i in range(2)) / 2
    return [kind for kind, hit in (('bytes', total - by4 < BYTES * total), ('halfwords', by2 - by4 < HALFWORDS * total),
                                   ('ADPCM', adpcm(window))) if hit]


def windows(data):
    return [(offset, data[offset:offset + WINDOW]) for offset in range(0, len(data) - WINDOW + 1, WINDOW)]


def gap_windows(data):
    """[(offset, window, where)] between and after the aligned windows: one at each half step (4096k + 2048) and one ending
    at the section's end (unless a window already ends there), so data that straddles two aligned windows, or lies in the
    section's last part window, is tested too (m7-toolcarry8, codeentry1fix2 review P3)."""
    last = len(data) - WINDOW
    out = [(offset, data[offset:offset + WINDOW], 'half-step') for offset in range(WINDOW // 2, last + 1, WINDOW)]
    if last > 0 and last % (WINDOW // 2):
        out.append((last, data[last:], 'end'))
    return out


def headerless(data):
    """The aligned windows' hits, then the gap windows' (gap_windows()). A gap window is tested only when it overlaps no
    window flagged before it (that data is reported already) and neither of its halves is one repeated byte (a window
    half padding, half fill would look like pixels: no window it overlaps carries it); its hits name `window`."""
    hits = [{'offset': offset, 'size': WINDOW, 'kind': '+'.join(found)}
            for offset, window in windows(data) if (found := kinds(window))]
    half = WINDOW // 2
    for offset, window, where in gap_windows(data):
        if any(h['offset'] < offset + WINDOW and offset < h['offset'] + h['size'] for h in hits):
            continue
        if len(set(window[:half])) == 1 or len(set(window[half:])) == 1:
            continue
        if found := kinds(window):
            hits.append({'offset': offset, 'size': WINDOW, 'kind': '+'.join(found), 'window': where})
    return sorted(hits, key=lambda h: h['offset'])


def tim_pixels(data):
    """The pixel bytes of each TIM: its header and palette are skipped."""
    for hit in codesnap.resource_headers(data):
        if hit['kind'] == 'TIM':
            pos = hit['offset'] + 8
            if struct.unpack_from('<I', data, hit['offset'] + 4)[0] & 8:
                pos += struct.unpack_from('<I', data, pos)[0]
            yield data[pos + 12:pos + struct.unpack_from('<I', data, pos)[0]]


def controls(root):
    """Window counts of known pictures, sound and code: {corpus: {windows, constant, flagged, kind: n}}."""
    found = {}

    def add(corpus, data):
        row = found.setdefault(corpus, Counter())
        for _, window in windows(data):
            hits = kinds(window)
            row.update(['windows'] + ['constant'] * (len(set(window)) == 1) + ['flagged'] * bool(hits) + hits)

    for path in sorted((root / 'build/us').rglob('*.o')):
        with path.open('rb') as stream:
            for section in ELFFile(stream).iter_sections():
                if section.name == '.text' and section['sh_type'] == 'SHT_PROGBITS':
                    add('code (.text)', section.data())
                elif section.name == '.data' and 'logo' in path.relative_to(root).parts:
                    for pixels in tim_pixels(section.data()):
                        add('LOGO pictures', pixels)
    for path in sorted((root / 'extract/us/disc').rglob('*.BIN')):
        try:
            chunks = mmlarc.walk_archive(path.read_bytes())
        except (ValueError, struct.error):
            continue  # not an archive
        for chunk in chunks:
            if chunk.header.type in (1, 5):
                add({1: 'disc textures', 5: 'disc VAB sound'}[chunk.header.type], chunk.payload[:chunk.header.size])
    return {corpus: dict(row) for corpus, row in found.items()}


def symbols(elf, section, offset, size):
    """[name, bytes to the next name] of each data symbol a window covers, the one it starts inside included.

    A picture is one long unbroken symbol; a window of many short ones is tables or scripts."""
    table = elf.get_section_by_name('.symtab')
    if not table:
        return []
    index, base = elf.get_section_index(section.name), section['sh_addr']
    marks = {}
    for s in table.iter_symbols():
        if (s['st_shndx'] == index and s.name and not s.name.endswith('.NON_MATCHING')
                and s['st_info']['type'] not in ('STT_SECTION', 'STT_FILE')):
            marks.setdefault(s['st_value'] - base, s.name)
    starts = sorted(marks)
    spans = [(start, end, marks[start]) for start, end in zip(starts, starts[1:] + [section['sh_size']])]
    return [[name, end - start] for start, end, name in spans if start < offset + size and end > offset]


def audit(root):
    units = {}
    paths = [p for prefix in ('build/us', 'expected/us') for p in (root / prefix).rglob('*')]
    for path in sorted(paths):
        name = path.relative_to(root).as_posix()
        if path.suffix not in ('.o', '.elf') or not codesnap.allowed(name):
            continue
        parts = path.parts[len(root.parts) + 2:]
        unit = parts[1].split('.')[0] if parts[0] == 'ovl' else parts[0].split('.')[0]
        row = units.setdefault(unit, {'files': 0, 'sections': 0, 'bytes': 0, 'findings': []})
        row['files'] += 1
        with path.open('rb') as stream:
            elf = ELFFile(stream)
            for section in elf.iter_sections():
                # Linked scripts merge data/rodata into unit-named output
                # sections (for example .st00_text). Scan every PROGBITS
                # section there so renamed/merged data cannot escape.
                if section['sh_type'] != 'SHT_PROGBITS' or (path.suffix != '.elf' and not
                        section.name.startswith(('.data', '.rodata', '.sdata'))):
                    continue
                data = section.data()
                row['sections'] += 1
                row['bytes'] += len(data)
                for hit in codesnap.resource_headers(data) + headerless(data):
                    row['findings'].append(dict(hit, file=name, section=section.name,
                                                symbols=symbols(elf, section, hit['offset'], hit['size']),
                                                file_offset=section['sh_offset'] + hit['offset']))
    return units


def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument('--root', type=Path, default=codesnap.ROOT)
    ap.add_argument('--output', type=Path, required=True)
    args = ap.parse_args()
    result = {'units': audit(args.root), 'controls': controls(args.root), 'old_snapshot_directories': sorted(
        p.name for p in codesnap.SNAPSHOTS.iterdir() if p.is_dir())}
    args.output.write_text(json.dumps(result, indent=2) + '\n')
    for unit, row in result['units'].items():
        print(f"{unit}: files={row['files']} sections={row['sections']} bytes={row['bytes']} findings={len(row['findings'])}")
    for corpus, row in result['controls'].items():
        print(f'control {corpus}: ' + ' '.join(f'{k}={v}' for k, v in row.items()))
    print('codesnap audit: complete; inspect findings before publishing')


if __name__ == '__main__':
    main()
