#!/usr/bin/env python3
"""Home-only resource census; report section sizes/offsets, never payload bytes.

Headerless heuristic: non-overlapping 4096-byte windows with >=16 distinct byte
values and entropy >=3 bits/byte; flag >=95% neighbouring samples differing by
at most 1 (4-bit indices), 4 (8-bit indices), or 2 per RGB555 channel. RGB555
also requires >=99% clear bit15. Zero fill and low-diversity numeric tables are
not candidates. This is a triage heuristic, not a proof against all encodings.
"""
import argparse
from collections import Counter
import json
import math
from pathlib import Path
import struct

from elftools.elf.elffile import ELFFile
import codesnap


def pixel_runs(data):
    hits = []
    for offset in range(0, len(data) - 4095, 4096):
        window = data[offset:offset + 4096]
        counts = Counter(window)
        entropy = -sum((n / 4096) * math.log2(n / 4096) for n in counts.values())
        if len(counts) < 16 or entropy < 3:
            continue
        nibble = [v for b in window for v in (b & 15, b >> 4)]
        words = struct.unpack('<2048H', window)
        tests = {
            '4-bit': sum(abs(a-b) <= 1 for a, b in zip(nibble, nibble[1:])) / (len(nibble)-1),
            '8-bit': sum(abs(a-b) <= 4 for a, b in zip(window, window[1:])) / 4095,
        }
        if sum(not (v & 0x8000) for v in words) / 2048 >= .99:
            tests['RGB555'] = sum(all(abs(((a >> c) & 31)-((b >> c) & 31)) <= 2
                                     for c in (0, 5, 10))
                                 for a, b in zip(words, words[1:])) / 2047
        for kind, score in tests.items():
            if score >= .95:
                hits.append({'offset': offset, 'size': 4096, 'kind': kind})
    return hits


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
                for hit in codesnap.resource_headers(data) + pixel_runs(data):
                    row['findings'].append(dict(hit, file=name, section=section.name,
                                                file_offset=section['sh_offset'] + hit['offset']))
    return units


def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument('--root', type=Path, default=codesnap.ROOT)
    ap.add_argument('--output', type=Path, required=True)
    args = ap.parse_args()
    result = {'units': audit(args.root), 'old_snapshot_directories': sorted(
        p.name for p in codesnap.SNAPSHOTS.iterdir() if p.is_dir())}
    args.output.write_text(json.dumps(result, indent=2) + '\n')
    for unit, row in result['units'].items():
        print(f"{unit}: files={row['files']} sections={row['sections']} bytes={row['bytes']} findings={len(row['findings'])}")
    print('codesnap audit: complete; inspect findings before publishing')


if __name__ == '__main__':
    main()
