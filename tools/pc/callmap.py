#!/usr/bin/env python3
"""The call map (m7-callmap1): when and from where each main C function runs over the release chain.

The call-map build of pc_game (`tools/pc/configure_pc.py --callmap`, build/pc-callmap; hooks in src/pc/callmap/callmap.c) writes one
table per leg, `<milestone id>.callmap.tsv`, when PC_CALLMAP_DIR is set. Replay the manifest with that build
(`release_check.py --no-build --program build/pc-callmap/pc_game`), then run `merge`; the old `release_check.py --farm --callmap` is retired.

  callmap.py merge --program PC_GAME | --nm NM.txt --config MANIFEST --legs DIR --out TABLE.tsv
      names every entered function and every call site from the program's symbol table (`nm -n -l --defined-only`) and merges the
      legs in manifest order: per function the total count, the legs it ran in, the first leg/pass with the game context at that call
      (Game_stage, title-controller entry D_800C1B61[0], Game_work state/sub, Scene_work active byte and scene mode byte 1), the
      caller chain of that first call (from the ancestry the hook kept for it: callers up to the first named one, `?` where a frame
      is unknown), the last leg/pass and the callers over all calls (the function holding each call site) with their counts.
      Every manifest entry must have its leg table, whole: a missing one, or one whose column header is not the writer's or whose data
      rows differ from its `functions=` count, or that ends mid-row (a cut-short write), is named and nothing is written (exit 1).
  callmap.py evidence --table TABLE.tsv SRC.c [SRC.c ...] [--all] [--tsv]
      one evidence row per function the source files define (default: the `func_` ones only): the merged facts (the scene as `off`
      or `mode N`) plus the nearest named caller of the first call (its own chain, never one joined from aggregate counts) or
      `never called`.

Exit 0, 1 when a manifest entry has no leg table or a cut-short one, 2 on a setup error. Test: tests/test_callmap.py.
"""
import argparse
import bisect
from pathlib import Path
import re
import subprocess
import sys

UNNAMED = re.compile(r'^(?:[a-z0-9]+__)?(?:func|D)_[0-9A-F]{8}$')
CONTEXT = ('stage', 'area', 'gmode', 'step', 'scene', 'smode')
COLUMNS = ('name', 'file', 'count', 'legs', 'first_leg', 'first_pass', *CONTEXT, 'first_chain', 'last_leg', 'last_pass', 'nlegs',
           'callers')
DEFN = re.compile(r'^(?!INCLUDE_|static\s+inline\b|typedef\b|#)[A-Za-z_][\w \t\*]*?[\s\*]([A-Za-z_]\w*)\s*\(([^;]*)$')


class SetupError(Exception):
    pass


def parse_nm(text):
    """(sorted addresses, [(name, file)]) of the text symbols in `nm -n -l --defined-only` output; file repo-relative or ''."""
    addrs, syms = [], []
    for line in text.splitlines():
        head, _, where = line.partition('\t')
        parts = head.split()
        if len(parts) != 3 or parts[1] not in 'tTwW':
            continue
        path = where.rsplit(':', 1)[0]
        cut = path.rfind('/src/')
        rel = path[cut + 1:] if cut >= 0 else (path if path.startswith('src/') else '')
        addrs.append(int(parts[0], 16))
        syms.append((parts[2], rel))
    order = sorted(range(len(addrs)), key=addrs.__getitem__)
    return [addrs[i] for i in order], [syms[i] for i in order]


def resolve(addrs, syms, addr):
    i = bisect.bisect_right(addrs, addr) - 1
    return syms[i] if i >= 0 else ('?', '')


def first_chain(addrs, syms, ancestry):
    """The callers of one call, innermost first, up to the first named one: `ancestry` is [(fn, site), ...] (the called function and
    its call site, then each shadow frame below it). A link is followed only when the frame below is the function that holds the
    site above it; otherwise (a frame the hooks never saw, or the chain ran out) the chain ends in '?'."""
    chain = []
    for k, (_, site) in enumerate(ancestry):
        i = bisect.bisect_right(addrs, site) - 1
        if i < 0:
            return chain + ['?']
        caller = syms[i][0]
        chain.append(caller)
        if not UNNAMED.match(caller):
            return chain
        if k + 1 >= len(ancestry) or ancestry[k + 1][0] != addrs[i]:
            return chain + ['?']
    return chain + ['?']


LEG_COLUMNS = ('fn', 'count', 'first_pass', 'last_pass', *CONTEXT, 'site_over', 'sites', 'ancestry')


class LegError(Exception):
    """A leg table that is there but not whole (m7-callmap1fix2): the merge names the leg and writes nothing (exit 1)."""


def read_leg(path):
    """[{fn, count, first_pass, last_pass, stage.., site_over, sites: [(addr, count)]}] of one leg table. The column header must be the
    writer's, the data rows exactly the `functions=` count of the first line, the last row ended: a table cut short (or run long) is a
    LegError."""
    rows = []
    text = Path(path).read_text()
    lines = text.splitlines()
    if not lines or not lines[0].startswith('# callmap 2 '):
        raise SetupError(f'{path}: not a callmap table')
    if not text.endswith('\n'):
        raise LegError(f'{path}: the last line has no newline (a write cut mid-row)')
    fields = dict(f.split('=', 1) for f in lines[0][len('# callmap 2 '):].split() if '=' in f)
    if not fields.get('functions', '').isdigit():
        raise LegError(f'{path}: no functions= count in the first line')
    if len(lines) < 2 or tuple(lines[1].split('\t')) != LEG_COLUMNS:
        raise LegError(f'{path}: the column header is missing or not the writer\'s')
    declared, data = int(fields['functions']), lines[2:]
    if len(data) != declared:
        raise LegError(f'{path}: {len(data)} data rows, the writer declared functions={declared} (a cut-short or overlong table)')
    header = LEG_COLUMNS
    for n, line in enumerate(data, 3):
        cells = line.split('\t')
        if len(cells) != len(header):
            raise LegError(f'{path}:{n}: {len(cells)} cells, {len(header)} columns (a cut-short row)')
        r = dict(zip(header, cells))
        sites = [s.split(':') for s in r.get('sites', '').split(',') if s]
        fn = int(r['fn'], 16)
        anc = r.get('ancestry', '').split(',')
        ancestry = [(fn, int(anc[0], 16))] + [tuple(int(x, 16) for x in a.split(':')) for a in anc[1:]] if anc[0] else []
        rows.append({'fn': fn, 'count': int(r['count']), 'first_pass': int(r['first_pass']),
                     'last_pass': int(r['last_pass']), **{k: int(r[k]) for k in CONTEXT}, 'site_over': int(r['site_over']),
                     'sites': [(int(a, 16), int(c)) for a, c in sites], 'ancestry': ancestry})
    return rows


def merge(nm_text, legs):
    """`legs`: [(leg id, rows)] in manifest order -> {name: merged row}."""
    addrs, syms = parse_nm(nm_text)
    out = {}
    for leg, rows in legs:
        for r in rows:
            name, rel = resolve(addrs, syms, r['fn'])
            m = out.get(name)
            if m is None:
                m = out[name] = {'name': name, 'file': rel, 'count': 0, 'legs': [], 'first_leg': leg, 'first_pass': r['first_pass'],
                                 **{k: r[k] for k in CONTEXT}, 'first_chain': '<'.join(first_chain(addrs, syms, r['ancestry'])),
                                 'callers': {}}
            m['count'] += r['count']
            if leg not in m['legs']:
                m['legs'].append(leg)
            m['last_leg'], m['last_pass'] = leg, r['last_pass']
            for site, n in r['sites']:
                caller = resolve(addrs, syms, site)[0]
                m['callers'][caller] = m['callers'].get(caller, 0) + n
            if r['site_over']:
                m['callers']['?more'] = m['callers'].get('?more', 0) + r['site_over']
    return out


def write_table(table, out):
    lines = ['\t'.join(COLUMNS)]
    for m in sorted(table.values(), key=lambda m: m['name']):
        callers = ';'.join(f'{c}:{n}' for c, n in sorted(m['callers'].items(), key=lambda kv: (-kv[1], kv[0])))
        row = {**m, 'legs': ','.join(m['legs']), 'nlegs': len(m['legs']), 'callers': callers}
        lines.append('\t'.join(str(row[c]) for c in COLUMNS))
    Path(out).write_text('\n'.join(lines) + '\n')


def read_table(path):
    lines = Path(path).read_text().splitlines()
    header = lines[0].split('\t')
    if tuple(header) != COLUMNS:
        raise SetupError(f'{path}: unexpected columns')
    table = {}
    for line in lines[1:]:
        r = dict(zip(header, line.split('\t')))
        r['callers'] = {c: int(n) for c, _, n in (x.rpartition(':') for x in r['callers'].split(';') if x)}
        r['legs'] = r['legs'].split(',') if r['legs'] else []
        table[r['name']] = r
    return table


def defined(path):
    """Names of the functions `path` defines in C (each once, file order)."""
    names, lines = [], Path(path).read_text().splitlines()
    for i, line in enumerate(lines):
        m = DEFN.match(line)
        if not m:
            continue
        rest = line[m.end(1):]
        nxt = lines[i + 1].strip() if i + 1 < len(lines) else ''
        if rest.rstrip().endswith('{') or nxt.startswith('{') or (not rest.rstrip().endswith(')') and not rest.rstrip().endswith(';')):
            if m.group(1) not in names:
                names.append(m.group(1))
    return names


def context(r):
    """The first call's context as printed: an inactive scene is `scene=off` (its mode byte is stale), an active one `scene=mode N`."""
    scene = f"mode {r['smode']}" if str(r['scene']) != '0' else 'off'
    return ' '.join(f'{k}={r[k]}' for k in CONTEXT[:4]) + f' scene={scene}'


def evidence(table, sources, all_names=False):
    rows = []
    for src in sources:
        rel = Path(src).as_posix()
        for name in defined(src):
            if not all_names and not UNNAMED.match(name):
                continue
            r = table.get(name)
            if r is None:
                rows.append({'name': name, 'file': rel, 'called': 'never'})
                continue
            top = sorted(r['callers'].items(), key=lambda kv: (-kv[1], kv[0]))[:4]
            rows.append({'name': name, 'file': rel, 'called': 'yes', 'count': r['count'], 'nlegs': len(r['legs']),
                         'first': f"{r['first_leg']}@{r['first_pass']}",
                         'context': context(r), 'last': f"{r['last_leg']}@{r['last_pass']}",
                         'callers': ', '.join(f'{c}:{n}' for c, n in top), 'nearest': r['first_chain'] or '?'})
    return rows


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.split('\n')[0])
    sub = ap.add_subparsers(dest='cmd', required=True)
    mg = sub.add_parser('merge')
    src = mg.add_mutually_exclusive_group(required=True)
    src.add_argument('--program', type=Path)
    src.add_argument('--nm', type=Path, help='saved `nm -n -l --defined-only` output of the program')
    mg.add_argument('--config', type=Path, required=True, help='the replayed manifest (its milestone order)')
    mg.add_argument('--legs', type=Path, required=True)
    mg.add_argument('--out', type=Path, required=True)
    ev = sub.add_parser('evidence')
    ev.add_argument('--table', type=Path, required=True)
    ev.add_argument('--all', action='store_true', help='every defined function, not only the func_ ones')
    ev.add_argument('--tsv', action='store_true')
    ev.add_argument('sources', nargs='+', type=Path)
    a = ap.parse_args(argv)
    try:
        if a.cmd == 'merge':
            import yaml
            ids = [e['id'] for e in yaml.safe_load(a.config.read_text())['milestones']]
            nm_text = a.nm.read_text() if a.nm else subprocess.run(['nm', '-n', '-l', '--defined-only', str(a.program)], check=True,
                                                                    capture_output=True, text=True).stdout
            found = {p.name[:-len('.callmap.tsv')]: p for p in a.legs.glob('*.callmap.tsv')}
            # a table of no entry (release_check's `pc_game --help` probe has no press file: `run`) is left out and named
            stray = sorted(set(found) - set(ids))
            missing = [i for i in ids if i not in found]
            if missing:     # m7-callmap1fix: a leg without its table would read as `never called`; no merged table then
                print(f'callmap: error: {len(missing)} of {len(ids)} manifest entries have no leg table: {", ".join(missing)}', file=sys.stderr)
                return 1
            legs = []
            for i in ids:
                try:
                    legs.append((i, read_leg(found[i])))
                except LegError as exc:     # m7-callmap1fix2: a short table would read as fewer functions called; no merged table
                    print(f'callmap: error: leg {i}: {exc}', file=sys.stderr)
                    return 1
            table = merge(nm_text, legs)
            write_table(table, a.out)
            print(f'callmap: {len(table)} functions from {len(ids)} legs -> {a.out}'
                  + (f' (left out, no entry: {", ".join(stray)})' if stray else ''))
            return 0
        rows = evidence(read_table(a.table), a.sources, a.all)
        keys = ('name', 'file', 'called', 'count', 'nlegs', 'first', 'context', 'last', 'callers', 'nearest')
        for r in rows:
            if a.tsv:
                print('\t'.join(str(r.get(k, '')) for k in keys))
            elif r['called'] == 'never':
                print(f"{r['name']} ({r['file']}): never called")
            else:
                print(f"{r['name']}: {r['count']} calls in {r['nlegs']} legs; first {r['first']} {r['context']}; last {r['last']}; "
                      f"callers (all calls) {r['callers']}; first call's chain {r['nearest']}")
        called = sum(r['called'] == 'yes' for r in rows)
        print(f'callmap: {called} of {len(rows)} functions called', file=sys.stderr)
        return 0
    except (OSError, ValueError, KeyError, SetupError, subprocess.CalledProcessError) as exc:
        print(f'callmap: error: {exc}', file=sys.stderr)
        return 2


if __name__ == '__main__':
    sys.exit(main())
