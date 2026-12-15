#!/usr/bin/env python3
"""Read-only adapter-plan dry runs. Never execute a worker, replay, build or legacy adapter."""
import ast
from pathlib import Path
import sys

import run

ROOT = Path(__file__).resolve().parents[2]
# Probe commands are representative adapter argv with invented payloads. run.py's
# dry run resolves the actual revision and routing but stops before publication.
ROWS = [
    ('raw run', 'tools/mjs/run.py', "args = ['mjs', mode", ['make', 'check'], False,
     'verified disc and extract inputs with a private image'),
    ('generic map', 'tools/mjs/suite.py', 'def submit_map(', ['invented', '{}', ':::', 'synthetic'], True,
     'same disc-reading entry; unknown commands have no proved closure'),
    ('tip tests', 'tools/mjs/tip_test.py', "str(ROOT / 'tools/mjs/run.py')", ['bash', '-ec', 'nice make check; nice make pc-check; nice make pc-test'], False,
     'disks/extract/asm; PS1 linked build and full PC build'),
    ('suite + mjswire make targets', 'Makefile', 'pc-test-mjs pc-test-quick-mjs pc-san-test-mjs:', ['bash', '-ec', 'nice make check; nice make pc-check; nice make pc-san-test'], False,
     'same tip adapter; build/us/main.elf and generated PC symbols'),
    ('function-test batches', 'tools/pc/functest_mjs.py', "args = ['mjs', 'map'", [], True,
     'binary-only input: clean REV/hash sidecar, pc_functest-{plain,san}-xz-SHA256 (debug stripped, xz; debug file stays home; --send-raw: pc_functest-{plain,san}-SHA256); embedded stdlib Python runner; san pins the build runtime image; <=16 CPUs/6G; no build or disc reads'),
    ('function binary build / large retry', 'tools/pc/functest_farm.py', 'group = mjs_suite.submit_map(', ['.venv/bin/python', 'tools/pc/functest_farm.py', '--mjs-worker', '{}', ':::', 'synthetic'], True,
     'one disc-reading build; first-attempt plain and sanitizer batches are portable; timeout/lost/137 retry at 24G with the private image'),
    ('gate pytest shards', 'tools/orch/gate_pytest_farm.py', 'group = mjs_suite.submit_map(', ['.venv/bin/python', 'tools/orch/gate_pytest_farm.py', '--mjs-worker', '{}', ':::', 'synthetic'], True,
     'entry verifies extract; class-farm does not prove source-only; /mjs/runs output; MJS GAP for a source-only variant: pinned pytest/dependency closure'),
    ('permuter + sweep', 'tools/permute_farm.py', "str(root / 'tools/mjs/run.py')", ['.venv/bin/python', 'tools/permute_farm.py', '--mjs-worker', 'invented-run'], False,
     'expected objects and game-derived target.s/target.o; /mjs/runs results'),
    ('PC builds', 'tools/pc/pc_farm_build.py', "str(root/'tools/mjs/run.py')", ['.venv/bin/python', 'tools/pc/pc_farm_build.py', '--mjs-worker', 'invented-run'], False,
     'build/us/main.elf, overlay ELF and generated linker symbols; /mjs/runs results'),
    ('Linux release replay', 'tools/pc/win/release_replay.py', 'a.program, a.chd, a.cue', ['.venv/bin/python', 'tools/pc/win/release_replay.py', 'linux'], False,
     'disc CHD, cards, replay captures and endpoint hashes; requires outer MJS job'),
    ('pc-check candidate', 'tools/pc/pc_check.py', 'syms_ld = root /', ['make', 'pc-check'], False,
     'entry verifies extract; checker reads build/pc/syms.ld when present; partial syntax shard not proved'),
    ('other PC unit tests', 'tools/mjs/suite.py', "choices=['pc-test'", ['make', 'pc-test-quick'], False,
     'full PC configuration uses main/overlay ELF; isolated source/tool closures unproved'),
    ('pc-gte-unit', 'tools/mjs/suite.py', 'if a.target in portable.KINDS:', ['sh', 'tools/mjs/portable_gte.sh'], False,
     'no: audited tracked source closure; synthetic zero RAM plus eight invented bytes; standard cc only'),
]


def location(path, needle):
    lines = (ROOT / path).read_text().splitlines()
    return f'{path}:{next(i for i, line in enumerate(lines, 1) if needle in line)}'


def main(argv=None):
    args = sys.argv[1:] if argv is None else argv
    if len(args) != 1:
        raise ValueError('usage: inventory.py COMMITTED_REV')
    rev = args[0]
    print('| Job kind | Reads disc-derived data / code evidence | Verdict | Why |')
    print('|---|---|---|---|')
    entry = location("tools/mjs/game/entry.sh", "verify(Path(name), name)")
    for kind, path, needle, command, mapped, reason in ROWS:
        allowed = kind in {'pc-gte-unit', 'function-test batches'}
        print(f'| {kind} | {location(path, needle)}' + ('' if allowed else '; ' + entry)
              + f' | {"audited inputs" if allowed else "private image (--game-data)"} | {reason} |')
    native = location('tools/pc/win/mjs_win.py', "submit = ['mjs', 'run'")
    replay = location('tools/pc/win/release_replay.py', 'a.program, a.chd, a.cue')
    print(f'| Windows native / release replay | {native}; {replay} | not portable | Native Windows routing; disc CHD/cards/hashes for replay; no Linux portable environment |')
    print('\nAdapter-plan dry runs (no workers or legacy CLI executed):')
    for kind, path, needle, command, mapped, reason in ROWS:
        print('DRY RUN: ' + kind, flush=True)
        if kind == 'function-test batches':
            print('mjs map --portable -d -c 1 -m 6G -t 10m --key inventory-only '
                  '--input pc_functest-plain-xz-SHA256 -- python3 -c EMBEDDED_RUNNER {} BINARY UNPACK ::: SYNTHETIC; no submit')
            continue
        options = ['--dry-run', '-d', '-c', '1', '-m', '2G', '-t', '10m', '--key', 'inventory-only']
        if kind == 'pc-gte-unit':
            options += ['--kind', kind, '--portable']
        rc = run.main([*(['--map'] if mapped else []), rev, *options, '--', *command])
        if rc:
            return rc
    tree = ast.parse((ROOT / 'tools/pc/win/mjs_win.py').read_text())
    submit = next(node for node in ast.walk(tree) if isinstance(node, ast.Assign)
                  and any(isinstance(t, ast.Name) and t.id == 'submit' for t in node.targets))
    print('DRY RUN: Windows native / release replay: ' + ast.unparse(submit.value)
          + '; staged inputs and batch script; --key content digest; no submit')
    print('Retired autodecomp/walk CLIs are not MJS submit paths (no jobs launched).')
    return 0


if __name__ == '__main__':
    sys.exit(main())
