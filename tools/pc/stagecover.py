#!/usr/bin/env python3
"""Census of stage 0-30 from a complete, traced release_check results.json.

Print the Markdown table, or compare it with the table delimited by the
stagecover comments in --check DOC. Use the manifest from the measured run.
"""
import argparse
from collections import defaultdict
import json
from pathlib import Path

import yaml

import forge_census as fc
from release_check import CONFIG, ROOT

CHAIN = 'seg_lake_earned_mb_maingate_through'
# Title, post-ruin, attract/story, epilogue, Flutter flights and ending/credits.
# The unused entries in 22 and 24 have no play area (docs/pc-playthrough.md, P3).
SCENES = {1, 2, 7, 21, 22, 24, 30}
BEGIN = '<!-- stagecover: start -->'
END = '<!-- stagecover: end -->'
PLAY = ('Earned chain', 'Other unmodified', 'Inherited forge', 'Relocated-card play')
OTHER = ('Scene', 'Reached without recorded play', 'Relocated-card load', 'Sweep load only', 'Never reached')


def census(entries, result, chain_tip=CHAIN):
    ids = [e['id'] for e in entries]
    if chain_tip not in ids:
        raise ValueError(f'chain tip {chain_tip} is not in the manifest')
    rows = result['results']
    if ids != [r['id'] for r in rows] or not all(r['pass'] and r.get('stage_trace') for r in rows):
        raise ValueError('need a passing stage trace for every entry in this manifest, in order')
    chain = fc.chain(entries, chain_tip)
    if chain[0].get('start', 'new_game') != 'new_game' or any(fc.forged(e) for e in chain):
        raise ValueError(f'{chain_tip} must be an unmodified chain from New Game')
    earned = {e['id'] for e in chain}
    ancestry = {'new_game': {}}
    sweep = {}
    seen = [defaultdict(list) for _ in range(31)]
    for entry, row in zip(entries, rows):
        ident = entry['id']
        start = entry.get('start', 'new_game')
        inherited = ancestry[start]
        own = fc.forged(entry)
        ancestry[ident] = {**inherited, **own}
        sweep[ident] = entry.get('milestone') == 15 and 'stage' in own and 'pos' not in own
        relocated = bool(inherited.keys() & {'stage', 'entry', 'pos'})
        for visit in row['stage_visits']:
            stage, area = visit['stage'], visit['area']
            if sweep.get(start):
                # A sweep may transfer to another stage. Its contract is the requested window.
                if stage == inherited['stage']:
                    seen[stage]['Sweep load only'].append((visit['load'], ident, area))
                continue
            if stage not in SCENES and 'input' in visit:
                if ident in earned:
                    kind = 'Earned chain'
                elif not inherited:
                    kind = 'Other unmodified'
                elif relocated:
                    kind = 'Relocated-card play'
                else:
                    kind = 'Inherited forge'
                first = visit['input']
            else:
                if relocated:
                    kind = 'Relocated-card load'
                else:
                    kind = 'Scene' if stage in SCENES else 'Reached without recorded play'
                first = visit['load']
            seen[stage][kind].append((first, ident, area))
    return seen


def markdown(seen):
    lines = [BEGIN, '| Stage | Coverage | First pass / entry by coverage type | Areas |',
             '|---:|---|---|---|']
    for stage, evidence in enumerate(seen):
        kinds = [kind for kind in PLAY if evidence.get(kind)]
        if not kinds:
            kinds = [next(kind for kind in OTHER if kind == OTHER[-1] or evidence.get(kind))]
        witnesses, areas = [], []
        for kind in kinds:
            if evidence.get(kind):
                first, entry, area = min(evidence[kind])
                witnesses.append(f'{first} / `{entry}` (area {area})')
                areas.append(', '.join(str(a) for a in sorted({a for _, _, a in evidence[kind]})))
        lines.append(f'| {stage} | {" / ".join(kinds)} | {"<br>".join(witnesses) or "—"} | {" / ".join(areas) or "—"} |')
    return '\n'.join([*lines, END])


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('results', type=Path)
    parser.add_argument('--manifest', type=Path, default=ROOT / CONFIG)
    parser.add_argument('--chain-tip', default=CHAIN)
    parser.add_argument('--check', type=Path, metavar='DOC')
    args = parser.parse_args(argv)
    try:
        entries = yaml.safe_load(args.manifest.read_text())['milestones']
        table = markdown(census(entries, json.loads(args.results.read_text()), args.chain_tip))
        if args.check:
            doc = args.check.read_text()
            if doc.count(BEGIN) != 1 or doc.count(END) != 1 or table not in doc:
                raise ValueError(f'{args.check}: recorded stage table differs')
            print('stagecover: OK (31 stages)')
        else:
            print(table)
    except (OSError, ValueError, KeyError, yaml.YAMLError) as exc:
        parser.exit(1, f'stagecover: {exc}\n')
    return 0


if __name__ == '__main__':
    raise SystemExit(main())
