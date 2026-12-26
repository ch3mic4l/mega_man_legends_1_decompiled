#!/usr/bin/env python3
"""The framebuffer census of the 2.0 renderer (row V11, docs/design-2.0/renderer-plan.md, "Framebuffer census"): where the game uses
the picture itself as a texture, copies it inside VRAM, reads it back or uploads over it. The census itself is taken by pc_game's
developer hook (src/pc/gpu/fbcensus.h): with PC_FBCENSUS_DIR=DIR in the environment each run writes DIR/<press file name>.fbcensus.tsv.
This tool merges those tables over a replay manifest and names who built each case.

  vk_fbcensus.py merge --legs DIR --config MANIFEST (--program PC_GAME | --nm NM.txt) --out TABLE.tsv [--symbols DIR] [--overlays YAML]
      reads one table per manifest entry (`milestones: [{id: ...}, ...]`), checks each (head line, columns, every field, the end line's
      count; an area is a region, its rectangles joined by `+`: an access that wraps at a VRAM edge or inside its texture page has
      more than one), names the call chain of every directly sent command from the program's symbol table (`nm -n -l --defined-only`) and the
      data symbol under every ordering-table packet (config/symbols.us.main.txt, and the stage's overlay file for an address in the
      overlay window), and writes one merged table. Prints the totals per class, the stages visited and not visited (the stage
      overlays of config/overlays.us.yaml), and a `GAP:` line for everything it could not read as clean: a manifest entry without a
      table, a table no entry names, a half-written table (`.tmp`), a table that fails a check, dropped rows, an access with more
      parts than the hook keeps, a packet outside the arena, a direct command without a named game function, a stage number the overlay table does not hold, a stage whose symbol
      file is missing or names nothing (its packets are then `buffer@ADDR`).
  vk_fbcensus.py report TABLE.tsv
      the merged table grouped into cases (class, command, areas, target, builder) with their counts, legs and stages: the list the
      design note's table is written from.

Nothing is cached or reused: every run reads every table again. Exit status: 0 clean, 1 at least one GAP, 2 a setup error (a missing
or unreadable input, a manifest of another shape, nm failed, config/symbols.us.main.txt missing or without a symbol, an output that
cannot be written).

The YAML it reads (the manifest, the overlay table), by the terms of YAML 1.1 as PyYAML's safe loader reads it. Accepted: a block or
flow mapping at the top, with other keys beside the one read; the list as a block or flow sequence of block or flow mappings, with
other keys; an `id` that is a plain, single-quoted or double-quoted scalar, also under an explicit `!!str` tag or through an alias;
anchors and aliases anywhere. Refused (setup error): a document that does not parse or needs a tag the safe loader does not know, a
top that is no mapping, a key read (`milestones`, `units`, an entry's `id`) twice in its mapping, a list that is none, a manifest
entry that is no mapping, an `id` that is no string or not a plain name (`[A-Za-z0-9][A-Za-z0-9._-]*`: so no block scalar's line end,
no path), an id twice. In the overlay table every entry of `units` is checked (stage_ids): one that is no mapping with a string `id`
and `kind`, an id twice, a stage entry not named `stNN`, an entry named like a stage with another kind.
"""
import argparse
import bisect
from pathlib import Path
import re
import subprocess
import sys

import yaml

sys.path.insert(0, str(Path(__file__).resolve().parent))
import callmap  # noqa: E402

ROOT = Path(__file__).resolve().parents[2]
VERSION = '2'
CLASSES = ('TEX', 'TEXPAGE', 'CLUT', 'COPY', 'READ', 'UPLOAD')          # the closed lists the hook writes (fbcensus.c)
VIAS = ('ot', 'direct')
TARGETS = ('none', 'display', 'display-last', 'drawn', 'drawn-last')
CALLER_MODES = ('backtrace', 'none')
COLUMNS = ['class', 'cmd', 'via', 'src', 'dst', 'tpage', 'clut', 'target', 'hit', 'count', 'first_frame', 'last_frame', 'first_pass',
           'last_pass', 'stage', 'packet', 'callers']
HEAD = re.compile(r'# fbcensus (\S+) leg=(\S+) frames=(\d+) commands=(\d+) textured=(\d+) uploads=(\d+) copies=(\d+) reads=(\d+) '
                  r'fills=(\d+) rows=(\d+) dropped=(\d+) area_over=(\d+) seen_over=(\d+) split_over=(\d+) stage_unknown=([01]) callers=(\S+) '
                  r'stages=(-|\d+(?:,\d+)*)(?: run=([0-9a-f]{16}))?')
SEEN = re.compile(r'# (display|area) (\d+),(\d+),(\d+),(\d+) frames=(\d+)\.\.(\d+)')
END = re.compile(r'# end rows=(\d+)')
RECT = re.compile(r'(\d+),(\d+),(\d+),(\d+)')
PS1_RAM = 0x80000000
PS1_RAM_SIZE = 0x200000
OVERLAY_WINDOW = 0x80100000         # the stage overlays' load address (config/overlays.us.yaml, `vram`)
SYMBOL_REACH = 0x4000               # a packet further than this past a symbol is not that symbol's (a primitive buffer)
GAME_DIRS = ('src/main/', 'src/ovl/', 'src/logo/')
LEG_SUFFIX = '.fbcensus.tsv'
MAX_PARTS = 6                       # FBCENSUS_MAX_PARTS: the rectangles of one region


MAIN_SYMBOLS = 'symbols.us.main.txt'


class SetupError(Exception):
    pass


class BadLeg(Exception):
    pass


def rect(text):
    """'-' or 'x,y,w,h' inside the 1024 x 512 VRAM -> None or the tuple."""
    if text == '-':
        return None
    m = RECT.fullmatch(text)
    if not m:
        raise BadLeg(f'unparsed rectangle {text!r}')
    x, y, w, h = map(int, m.groups())
    if w == 0 or h == 0 or x + w > 1024 or y + h > 512:
        raise BadLeg(f'rectangle {text!r} is empty or outside VRAM')
    return x, y, w, h


def region(text):
    """'-' or rectangles joined by `+` (an access split at the VRAM's edges and inside its texture page: fbcensus.h) -> None or the
    tuple of rectangles. At most MAX_PARTS, no two that share a word."""
    if text == '-':
        return None
    parts = tuple(rect(t) for t in text.split('+'))
    if len(parts) > MAX_PARTS:
        raise BadLeg(f'region {text!r} has more than {MAX_PARTS} rectangles')
    for i, a in enumerate(parts):
        for b in parts[:i]:
            if a[0] < b[0] + b[2] and b[0] < a[0] + a[2] and a[1] < b[1] + b[3] and b[1] < a[1] + a[3]:
                raise BadLeg(f'region {text!r}: two rectangles share a word')
    return parts


def number(text, what, base=10):
    if not re.fullmatch(r'[0-9A-Fa-f]+' if base == 16 else r'\d+', text):
        raise BadLeg(f'unparsed {what} {text!r}')
    return int(text, base)


def read_leg(path):
    """One table of the hook -> (head dict, rows). BadLeg names the first thing that is not as fbcensus.c writes it."""
    try:
        lines = Path(path).read_text().split('\n')
    except (OSError, UnicodeDecodeError) as e:
        raise BadLeg(f'unreadable ({e.__class__.__name__})')
    if not lines or lines[-1] != '':
        raise BadLeg('the last line is cut (no newline)')
    lines.pop()
    m = HEAD.fullmatch(lines[0]) if lines else None
    if not m:
        raise BadLeg('no `# fbcensus` head line')
    if m[1] != VERSION:
        raise BadLeg(f'format {m[1]!r}, this tool reads {VERSION!r}')
    if m[16] not in CALLER_MODES:
        raise BadLeg(f'unknown callers mode {m[16]!r}')
    names = ('frames', 'commands', 'textured', 'uploads', 'copies', 'reads', 'fills', 'rows', 'dropped', 'area_over', 'seen_over',
             'split_over')
    head = {'leg': m[2], 'callers': m[16], 'stage_unknown': int(m[15]), 'stages': [] if m[17] == '-' else [int(s) for s in m[17].split(',')],
            'displays': [], 'areas': []}
    head.update({n: int(m[3 + i]) for i, n in enumerate(names)})
    i = 1
    while i < len(lines) and (s := SEEN.fullmatch(lines[i])):
        head['displays' if s[1] == 'display' else 'areas'].append(tuple(int(v) for v in s.groups()[1:]))
        i += 1
    if i >= len(lines) or lines[i].split('\t') != COLUMNS:
        raise BadLeg('no column line (or other columns than this tool reads)')
    e = END.fullmatch(lines[-1])
    if not e or len(lines) - 1 <= i:
        raise BadLeg('no `# end` line: the table is cut')
    rows = []
    for n, line in enumerate(lines[i + 1:-1], i + 2):
        f = line.split('\t')
        try:
            if len(f) != len(COLUMNS):
                raise BadLeg(f'{len(f)} fields')
            r = dict(zip(COLUMNS, f))
            if r['class'] not in CLASSES:
                raise BadLeg(f"unknown class {r['class']!r}")
            if r['via'] not in VIAS:
                raise BadLeg(f"unknown route {r['via']!r}")
            if r['target'] not in TARGETS:
                raise BadLeg(f"unknown target {r['target']!r}")
            r['cmd'] = number(r['cmd'], 'command', 16)
            r['tpage'] = number(r['tpage'], 'texture page', 16)
            r['clut'] = number(r['clut'], 'palette', 16)
            for k in ('count', 'first_frame', 'last_frame', 'first_pass', 'last_pass'):
                r[k] = number(r[k], k)
            r['stage'] = number(r['stage'], 'stage') if r['stage'] != '-1' else -1
            for k in ('src', 'dst'):
                r[k] = region(r[k])
            r['hit'] = rect(r['hit'])
            if r['src'] is None or (r['dst'] is None) != (r['class'] != 'COPY') or (r['hit'] is None) != (r['target'] == 'none'):
                raise BadLeg('areas that do not fit the class or the target')
            if r['target'] == 'none' and r['class'] not in ('COPY', 'READ'):
                raise BadLeg(f"a {r['class']} row without a target")
            if r['count'] == 0 or r['last_frame'] < r['first_frame'] or r['last_pass'] < r['first_pass']:
                raise BadLeg('a count of 0 or a last before a first')
            if (r['packet'] == '-') != (r['via'] == 'direct'):
                raise BadLeg('a packet address that does not fit the route')
            r['packet'] = None if r['packet'] == '-' else number(r['packet'], 'packet', 16)
            r['callers'] = [] if r['callers'] == '-' else [number(c, 'caller', 16) for c in r['callers'].split(',')]
            if r['callers'] and r['via'] != 'direct':
                raise BadLeg('a call chain on an ordering-table packet')
        except BadLeg as err:
            raise BadLeg(f'line {n}: {err}')
        rows.append(r)
    if int(e[1]) != len(rows) or head['rows'] != len(rows):
        raise BadLeg(f"{len(rows)} rows, the head says {head['rows']} and the end line {e[1]}")
    return head, rows


ID_NAME = re.compile(r'[A-Za-z0-9][A-Za-z0-9._-]*')


def load_yaml(path, what, keys):
    """safe_load of `path`, refusing a mapping (the top, or an entry of a sequence right under it) that holds one of `keys` twice:
    PyYAML would keep the last and say nothing."""
    try:
        text = Path(path).read_text()
        node = yaml.compose(text, Loader=yaml.SafeLoader)
        doc = yaml.safe_load(text)
    except (OSError, UnicodeDecodeError, yaml.YAMLError) as e:
        raise SetupError(f'{path}: unreadable {what} ({e.__class__.__name__})')
    maps = [node] if isinstance(node, yaml.MappingNode) else []
    for m in list(maps):
        for _, v in m.value:
            if isinstance(v, yaml.SequenceNode):
                maps += [x for x in v.value if isinstance(x, yaml.MappingNode)]
    for m in maps:
        seen = [k.value for k, _ in m.value if isinstance(k, yaml.ScalarNode)]
        for k in keys:
            if seen.count(k) > 1:
                raise SetupError(f'{path}: key `{k}` twice in one mapping')
    return doc


def manifest_ids(path):
    """The ids of a replay manifest. Accepted: a YAML mapping whose `milestones` is a non-empty block or flow sequence of mappings,
    each with a string `id` that is a plain name (ID_NAME), no repeat (the forms: the module's text). Anything else is a setup error."""
    doc = load_yaml(path, 'manifest', ('milestones', 'id'))
    entries = doc.get('milestones') if isinstance(doc, dict) else None
    if not isinstance(entries, list) or not entries:
        raise SetupError(f'{path}: not a manifest (a mapping with a non-empty `milestones` list)')
    ids = []
    for e in entries:
        if not isinstance(e, dict) or not isinstance(e.get('id'), str) or not ID_NAME.fullmatch(e['id']):
            raise SetupError(f'{path}: an entry without a string `id` that is a plain name')
        if e['id'] in ids:
            raise SetupError(f"{path}: id {e['id']!r} twice")
        ids.append(e['id'])
    return ids


STAGE_ID = re.compile(r'st[0-9a-f]{2}')
STAGE_LIKE = re.compile(r'st_?[0-9a-f]+', re.I)


def stage_ids(path):
    """{stage number: overlay id} of the stage overlays (`units:` entries `- id: stNN`, `kind: stage`; NN the stage number in hex).
    Every entry is checked, beside good ones too, and one bad entry refuses the table (a stage left out would shrink the list the
    coverage is counted against and nobody would see it): an entry must be a mapping with a string `id` and a string `kind`, no id
    twice; an entry of kind `stage` must be named `stNN` (two lower-case hex digits; so no stage number twice either); and an entry
    named like a stage (`st` and hex digits, any case, `_` allowed), or whose kind is `stage` in another spelling, is refused."""
    doc = load_yaml(path, 'overlay table', ('units', 'id', 'kind'))
    entries = doc.get('units') if isinstance(doc, dict) else None
    if not isinstance(entries, list):
        raise SetupError(f'{path}: not an overlay table')
    out, ids = {}, set()
    for n, e in enumerate(entries, 1):
        if not isinstance(e, dict) or not isinstance(e.get('id'), str) or not isinstance(e.get('kind'), str):
            raise SetupError(f'{path}: entry {n} of `units` is no mapping with a string `id` and a string `kind`')
        if e['id'] in ids:
            raise SetupError(f"{path}: id {e['id']!r} twice")
        ids.add(e['id'])
        if e['kind'] == 'stage':
            if not STAGE_ID.fullmatch(e['id']):
                raise SetupError(f"{path}: the stage entry {e['id']!r} is not named `stNN` (two lower-case hex digits)")
            out[int(e['id'][2:], 16)] = e['id']
        elif e['kind'].strip().lower() == 'stage' or STAGE_LIKE.fullmatch(e['id']):
            raise SetupError(f"{path}: the entry {e['id']!r} is named like a stage and its kind is {e['kind']!r}, not `stage`")
    if not out:
        raise SetupError(f'{path}: no stage overlay')
    return out


def load_symbols(path):
    """Sorted [(address, name)] of a symbol file: its `name = 0xADDR;` lines (other lines, comments and blank ones, are not symbols).
    [] when the file does not exist, cannot be read or holds no such line: the caller turns that into a setup error or a GAP."""
    try:
        text = Path(path).read_text()
    except (OSError, UnicodeDecodeError):
        return []
    return sorted((int(a, 16), n) for n, a in re.findall(r'^(\w+)\s*=\s*0x([0-9A-Fa-f]+);', text, re.M))


class Namer:
    def __init__(self, nm_text, symbols_dir, stages):
        self.addrs, self.syms = callmap.parse_nm(nm_text)
        if not self.addrs:
            raise SetupError('the symbol table names no function')
        self.dir = Path(symbols_dir)
        self.stages = stages
        self.files = {}
        self.unnamed = set()        # the stages whose symbol file was asked for and gave no symbol
        if not self.table(MAIN_SYMBOLS)[0]:
            raise SetupError(f'{self.dir / MAIN_SYMBOLS}: missing, unreadable or without a symbol')

    def table(self, name):
        if name not in self.files:
            syms = load_symbols(self.dir / name)
            self.files[name] = ([a for a, _ in syms], [n for _, n in syms])
        return self.files[name]

    def packet(self, off, stage):
        """The data symbol an ordering-table packet lies in or just after, or `buffer@ADDR`; None when the offset is no PS1 RAM address."""
        if off >= PS1_RAM_SIZE:
            return None
        addr = PS1_RAM + off
        name = MAIN_SYMBOLS
        if addr >= OVERLAY_WINDOW and stage in self.stages:
            name = f'symbols.us.ovl.{self.stages[stage]}.txt'
        addrs, names = self.table(name)
        if not addrs:
            self.unnamed.add(stage)
        i = bisect.bisect_right(addrs, addr) - 1
        if i < 0 or addr - addrs[i] > SYMBOL_REACH:
            return f'buffer@{addr:08X}'
        return names[i] if addr == addrs[i] else f'{names[i]}+0x{addr - addrs[i]:X}'

    def chain(self, callers):
        """(the game function that sent a direct command, the libgpu call it used), from the call chain; '?' where none is named."""
        via = '?'
        for a in callers:
            name, file = callmap.resolve(self.addrs, self.syms, a - 1)      # a return address: the call is the byte before
            if file.startswith(GAME_DIRS):
                return name, via
            if file.startswith('src/pc/psyq/'):
                via = name
        return '?', via


def merge(ids, legs_dir, namer):
    """-> (merged rows, summary dict, GAP lines)."""
    gaps, rows = [], []
    legs_dir = Path(legs_dir)
    if not legs_dir.is_dir():
        raise SetupError(f'{legs_dir}: no such folder')
    present = sorted(p.name for p in legs_dir.iterdir())
    for name in present:
        if name.endswith('.tmp'):
            gaps.append(f'{name}: a half-written table (the run ended while writing)')
        elif not name.endswith(LEG_SUFFIX) or name[:-len(LEG_SUFFIX)] not in ids:
            gaps.append(f'{name}: no manifest entry names it')
    half = {name[:-len(LEG_SUFFIX + '.tmp')] for name in present if name.endswith(LEG_SUFFIX + '.tmp')}
    total = {k: 0 for k in ('frames', 'commands', 'textured', 'uploads', 'copies', 'reads', 'fills')}
    stages, displays, areas, read = set(), set(), set(), 0
    for i in ids:
        path = legs_dir / (i + LEG_SUFFIX)
        if i in half:
            continue        # its GAP line is above; a table beside a left-over temporary file is an earlier run's
        if not path.is_file():
            gaps.append(f'{i}: no table (the replay did not run to its end, or ran without the census)')
            continue
        try:
            head, leg_rows = read_leg(path)
            if head['leg'] != i:
                raise BadLeg(f"the table is leg {head['leg']!r}'s")
        except BadLeg as e:
            gaps.append(f'{i}: {e}')
            continue
        read += 1
        for k in total:
            total[k] += head[k]
        stages.update(head['stages'])
        for n in head['stages']:
            if n not in namer.stages:
                gaps.append(f'{i}: stage {n} is not in the overlay table')
        displays.update(d[:4] for d in head['displays'])
        areas.update(d[:4] for d in head['areas'])
        if head['dropped']:
            gaps.append(f"{i}: {head['dropped']} case(s) dropped (the hook's table was full)")
        if head['split_over']:
            gaps.append(f"{i}: {head['split_over']} access(es) with more parts than the hook keeps (the parts past it were not compared "
                        'with the picture)')
        if head['area_over'] or head['seen_over']:
            gaps.append(f"{i}: more drawn areas or display rectangles than the hook keeps ({head['area_over']} + {head['seen_over']} not kept)")
        if head['stage_unknown']:
            gaps.append(f'{i}: a frame without a stage number')
        for r in leg_rows:
            r['leg'] = i
            if r['via'] == 'direct':
                fn, call = namer.chain(r['callers'])
                r['builder'] = f'{fn} ({call})'
                if fn == '?':
                    gaps.append(f"{i}: a direct {r['class']} (command {r['cmd']:02X}h, pass {r['first_pass']}) without a named game function"
                                + (' (the program records no call chains)' if head['callers'] == 'none' else ''))
            else:
                sym = namer.packet(r['packet'], r['stage'])
                if sym is None:
                    gaps.append(f"{i}: an ordering-table {r['class']} whose packet is outside PS1 RAM (offset {r['packet']:08X})")
                    sym = 'unparsed'
                r['builder'] = sym
            rows.append(r)
    for n in sorted(namer.unnamed):
        gaps.append(f'stage {n}: symbols.us.ovl.{namer.stages[n]}.txt is missing, unreadable or without a symbol '
                    '(its packets in the overlay window are named as buffers)')
    summary = {'legs': len(ids), 'read': read, 'stages': sorted(stages), 'displays': sorted(displays), 'areas': sorted(areas), **total}
    return rows, summary, gaps


OUT_COLUMNS = ['leg', 'class', 'cmd', 'via', 'src', 'dst', 'tpage', 'clut', 'target', 'hit', 'count', 'first_frame', 'last_frame',
               'first_pass', 'last_pass', 'stage', 'builder']


def show_rect(r):
    return '-' if r is None else '%d,%d,%d,%d' % r


def show_region(r):
    return '-' if r is None else '+'.join(show_rect(x) for x in r)


def write_table(rows, out):
    with open(out, 'w') as f:
        f.write('# fbcensus-merged 2\n' + '\t'.join(OUT_COLUMNS) + '\n')
        for r in rows:
            v = dict(r, cmd=f"{r['cmd']:02X}", tpage=f"{r['tpage']:03X}", clut=f"{r['clut']:04X}", src=show_region(r['src']),
                     dst=show_region(r['dst']), hit=show_rect(r['hit']))
            f.write('\t'.join(str(v[c]) for c in OUT_COLUMNS) + '\n')
        f.write(f'# end rows={len(rows)}\n')


def read_table(path):
    try:
        lines = Path(path).read_text().split('\n')
    except (OSError, UnicodeDecodeError) as e:
        raise SetupError(f'{path}: unreadable ({e.__class__.__name__})')
    if len(lines) < 4 or lines[0] != '# fbcensus-merged 2' or lines[1].split('\t') != OUT_COLUMNS or lines[-1] != '':
        raise SetupError(f'{path}: not a merged census table')
    e = END.fullmatch(lines[-2])
    rows = [dict(zip(OUT_COLUMNS, line.split('\t'))) for line in lines[2:-2]]
    if not e or int(e[1]) != len(rows) or any(len(r) != len(OUT_COLUMNS) or r['class'] not in CLASSES or not r['count'].isdigit() for r in rows):
        raise SetupError(f'{path}: the merged table is cut or changed')
    return rows


def cases(rows):
    """The merged rows grouped by what the renderer must tell apart: [(key, count, legs, stages, first leg)]."""
    groups = {}
    for r in rows:
        builder = re.sub(r'\+0x[0-9A-F]+$', '', r['builder'])
        builder = 'buffer' if builder.startswith('buffer@') else builder
        if r['class'] == 'TEXPAGE':
            key = (r['class'], '', r['via'], r['src'], r['dst'], r['target'], r['hit'], '')
        else:
            key = (r['class'], r['cmd'], r['via'], r['src'], r['dst'], r['target'], r['hit'], builder)
        g = groups.setdefault(key, [0, set(), set(), r['leg']])
        g[0] += int(r['count'])
        g[1].add(r['leg'])
        g[2].add(r['stage'])
    return [(k, v[0], len(v[1]), sorted(v[2], key=int), v[3]) for k, v in sorted(groups.items())]


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = ap.add_subparsers(dest='cmd', required=True)
    m = sub.add_parser('merge')
    m.add_argument('--legs', type=Path, required=True)
    m.add_argument('--config', type=Path, required=True)
    src = m.add_mutually_exclusive_group(required=True)
    src.add_argument('--program', type=Path)
    src.add_argument('--nm', type=Path, help='saved `nm -n -l --defined-only` output of the program')
    m.add_argument('--out', type=Path, required=True)
    m.add_argument('--symbols', type=Path, default=ROOT / 'config')
    m.add_argument('--overlays', type=Path, default=ROOT / 'config/overlays.us.yaml')
    r = sub.add_parser('report')
    r.add_argument('table', type=Path)
    a = ap.parse_args(argv)
    try:
        if a.cmd == 'report':
            rows = read_table(a.table)
            print('class\tcmd\tvia\tsrc\tdst\ttarget\thit\tbuilder\tcount\tlegs\tstages\tfirst leg')
            for key, count, legs, stages, first in cases(rows):
                print('\t'.join([*key, str(count), str(legs), ','.join(stages), first]))
            print(f'vk_fbcensus: {len(rows)} rows, {len(cases(rows))} cases')
            return 0
        ids = manifest_ids(a.config)
        stages = stage_ids(a.overlays)
        if a.nm:
            try:
                nm_text = a.nm.read_text()
            except (OSError, UnicodeDecodeError) as e:
                raise SetupError(f'{a.nm}: unreadable ({e.__class__.__name__})')
        else:
            try:
                p = subprocess.run(['nm', '-n', '-l', '--defined-only', str(a.program)], capture_output=True, text=True)
            except OSError as e:
                raise SetupError(f'nm did not start ({e.__class__.__name__})')
            if p.returncode != 0:
                raise SetupError(f'nm failed on {a.program} (exit {p.returncode}): {p.stderr.strip()[:200]}')
            nm_text = p.stdout
        rows, s, gaps = merge(ids, a.legs, Namer(nm_text, a.symbols, stages))
        try:
            write_table(rows, a.out)
        except OSError as e:
            raise SetupError(f'{a.out}: cannot be written ({e.__class__.__name__})')
    except SetupError as e:
        print(f'vk_fbcensus: setup error: {e}', file=sys.stderr)
        return 2
    per = {c: [0, 0] for c in CLASSES}
    for r in rows:
        per[r['class']][0] += 1
        per[r['class']][1] += r['count']
    print(f"vk_fbcensus: {s['read']} of {s['legs']} legs read; {s['frames']} frames, {s['commands']} GP0 commands, {s['textured']} textured "
          f"primitives, {s['uploads']} uploads, {s['copies']} VRAM copies, {s['reads']} VRAM reads, {s['fills']} fills")
    for c in CLASSES:
        print(f'vk_fbcensus: {c}: {per[c][0]} rows, {per[c][1]} occurrences')
    print('vk_fbcensus: display rectangles: ' + (' '.join('%d,%d,%d,%d' % d for d in s['displays']) or 'none'))
    print('vk_fbcensus: drawn areas: ' + (' '.join('%d,%d,%d,%d' % d for d in s['areas']) or 'none'))
    missing = sorted(set(stages) - set(s['stages']))
    print(f"vk_fbcensus: stages visited ({len(set(s['stages']) & set(stages))} of {len(stages)}): " + ','.join(str(n) for n in s['stages']))
    print('vk_fbcensus: stages not visited: ' + (','.join(f'{n} ({stages[n]})' for n in missing) or 'none'))
    for g in gaps:
        print(f'GAP: {g}')
    print(f'vk_fbcensus: {len(rows)} rows merged to {a.out}; {len(gaps)} GAP line(s)')
    return 1 if gaps else 0


if __name__ == '__main__':
    sys.exit(main())
