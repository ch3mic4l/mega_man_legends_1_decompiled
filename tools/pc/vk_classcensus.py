#!/usr/bin/env python3
"""The class census of the 2.0 renderer (docs/design-2.0/renderer-plan.md, "Scenes for the side-by-side check"): which run of the
game holds each kind of drawing (a dithered polygon, a texture window, a line, a VRAM copy, a read, each semi-transparency mode,
the mask bit, a button picture of the text font), and at which pass of the frame loop it first comes. The counting is pc_game's developer hook
(src/pc/gpu/classcensus.h): with PC_CLASSCENSUS_DIR=DIR in the environment each run writes DIR/<press file name>.classcensus.txt
(`run` without a press file). A headless run draws nothing unless PC_FBCENSUS_DIR is set as well; this tool needs that census's
table of the same run beside each table anyway (below).

  vk_classcensus.py merge [--legs DIR --config MANIFEST] [--stages DIR --overlays YAML] [--out FILE]
      --legs DIR --config MANIFEST    one run per manifest entry (`milestones: [{id: ...}, ...]`): DIR/<id>.classcensus.txt
      --stages DIR --overlays YAML    one run per stage overlay of YAML (`units:` entries of `kind: stage`, `id: stNN`, NN the
                                      stage number in hex): DIR/ss<N>/run.classcensus.txt, N decimal
      (at least one of the two pairs). Beside every table its run's framebuffer-census table is read: the same folder, the same
      name with `.fbcensus.tsv`.

Every table is checked before a figure of it is used; what cannot be read as clean is one `GAP:` line and nothing of that run is
counted:
  * an expected run without a table, a table no run names, a half-written table (a left-over `.tmp` of
    either census's table: the writers publish nothing beside one, so the tables there may be an earlier run's);
  * a table that is not as classcensus.c writes it (head line, the 20 kinds in their order, every field, the end line);
  * `heard` 0 (the run drew nothing: no renderer was installed) or `heard` other than the software GPU's own count `gpu` (somebody
    else held the tap);
  * a count that is not the software GPU's own for the same group (polygons, lines, rectangles, fills, transfers), or not the
    framebuffer census's for the same run (commands, frames, fills, uploads, copies, reads): the two other counters are other
    code (gpu_soft.c's decoder, fbcensus.c's observer);
  * a missing or unreadable framebuffer-census table.
Printed: per kind the runs that hold it, the commands, and the shortest run: the one whose first command of the kind comes at the
earliest pass (ties: the run named first), with that pass; a kind no clean run holds is `NOT SEEN in R runs, P passes`. Last line
`vk-classcensus: R runs, K of 20 kinds seen, G gaps`. Nothing is cached. Exit status: 0 clean, 1 at least one GAP, 2 a setup
error (no pair given, a missing folder or manifest, a manifest or overlay table of another shape, an unwritable --out)."""
import argparse
import re
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import vk_fbcensus as fb  # noqa: E402

VERSION = '2'
# the closed list classcensus.c writes, in its order
KINDS = ('polygon', 'rectangle', 'fill', 'upload', 'line', 'polyline', 'copy', 'read', 'dither-polygon', 'dither-line',
         'window-polygon', 'window-rectangle', 'semi-0', 'semi-1', 'semi-2', 'semi-3', 'mask-set', 'mask-check', 'button-cell',
         'line-inside')
HEAD_KEYS = ('passes', 'heard', 'gpu', 'frames', 'gpu_polygons', 'gpu_lines', 'gpu_rects', 'gpu_fills', 'gpu_transfers')
HEAD = re.compile(r'# classcensus (\S+) leg=(\S+) ' + ' '.join(k + r'=(\d+)' for k in HEAD_KEYS) + r'(?: run=(\S+))*')
# the run mark both tables of one run of pc_game carry in their head (fbcensus.c, fbcensus_run_mark): 16 hex digits
MARK = re.compile(r'[0-9a-f]{16}')
MARK_FIELD = re.compile(r' run=(\S*)')
ROW = re.compile(r'([a-z0-9-]+) (\d+) (\d+|-) (\d+|-) (\d+|-) ([0-9A-F]{2}|-)')
END = re.compile(r'# end rows=(\d+)')
SUFFIX = '.classcensus.txt'
FB_SUFFIX = fb.LEG_SUFFIX
# every table a run of pc_game publishes for this tool: each is written as <name>.tmp and then takes its name, so a left-over
# <name>.tmp is a publication that did not end, and later runs of that name are refused (classcensus.c, fbcensus.c)
TABLES = (SUFFIX, FB_SUFFIX)
# which command bytes a kind's first command may have (psx-spx's groups), for the first_cmd field
GROUPS = {'polygon': (0x20, 0x3F), 'rectangle': (0x60, 0x7F), 'fill': (0x02, 0x02), 'upload': (0xA0, 0xBF), 'line': (0x40, 0x5F),
          'polyline': (0x40, 0x5F), 'copy': (0x80, 0x9F), 'read': (0xC0, 0xDF), 'dither-polygon': (0x20, 0x3F),
          'dither-line': (0x40, 0x5F), 'window-polygon': (0x20, 0x3F), 'window-rectangle': (0x60, 0x7F), 'semi-0': (0x20, 0x7F),
          'semi-1': (0x20, 0x7F), 'semi-2': (0x20, 0x7F), 'semi-3': (0x20, 0x7F), 'mask-set': (0x20, 0xBF), 'mask-check': (0x20, 0xBF),
          'button-cell': (0x64, 0x7F), 'line-inside': (0x40, 0x5F)}


class BadLeg(Exception):
    pass


def run_mark(head_line):
    """The run mark of a table's head line (either census's). BadLeg: none, more than one, or not 16 hex digits."""
    marks = MARK_FIELD.findall(head_line)
    if len(marks) != 1:
        raise BadLeg('no run mark' if not marks else f'{len(marks)} run marks')
    if not MARK.fullmatch(marks[0]):
        raise BadLeg(f'the run mark {marks[0]!r} is not 16 hex digits')
    return marks[0]


def fb_run_mark(path):
    """The run mark of the framebuffer census's table (its head line), read here: that tool's reader does not hand it on."""
    try:
        with open(path, encoding='utf-8') as f:
            first = f.readline()
    except (OSError, UnicodeDecodeError) as e:
        raise BadLeg(f'unreadable ({e.__class__.__name__})')
    if not first.endswith('\n'):
        raise BadLeg('the head line is cut')
    return run_mark(first[:-1])


def read_leg(path):
    """One table of the hook -> (head dict, {kind: row dict}). BadLeg names the first thing that is not as classcensus.c writes it."""
    try:
        text = Path(path).read_text()
    except (OSError, UnicodeDecodeError) as e:
        raise BadLeg(f'unreadable ({e.__class__.__name__})')
    lines = text.split('\n')
    if lines[-1] != '':
        raise BadLeg('the last line is cut (no newline)')
    lines.pop()
    m = HEAD.fullmatch(lines[0]) if lines else None
    if not m:
        raise BadLeg('no `# classcensus` head line')
    if m[1] != VERSION:
        raise BadLeg(f'format {m[1]!r}, this tool reads {VERSION!r}')
    head = {'leg': m[2], **{k: int(m[3 + i]) for i, k in enumerate(HEAD_KEYS)}}
    try:
        head['run'] = run_mark(lines[0])
    except BadLeg as e:
        raise BadLeg(f'{e} (a table without one cannot be told from an earlier run\'s)')
    e = END.fullmatch(lines[-1]) if len(lines) > 1 else None
    if not e:
        raise BadLeg('no `# end` line: the table is cut')
    body = lines[1:-1]
    if int(e[1]) != len(body) or len(body) != len(KINDS):
        raise BadLeg(f'{len(body)} rows, the end line says {e[1]} and the list has {len(KINDS)} kinds')
    rows = {}
    for n, (kind, line) in enumerate(zip(KINDS, body), 2):
        r = ROW.fullmatch(line)
        if not r:
            raise BadLeg(f'line {n}: unparsed row {line!r}')
        if r[1] != kind:
            raise BadLeg(f'line {n}: kind {r[1]!r} where the list has {kind!r}')
        count = int(r[2])
        rest = r.groups()[2:]
        if count == 0:
            if rest != ('-', '-', '-', '-'):
                raise BadLeg(f'line {n}: a count of 0 with a first pass')
            rows[kind] = {'count': 0}
            continue
        if '-' in rest:
            raise BadLeg(f'line {n}: a count without its first pass')
        first, last, frame, cmd = int(r[3]), int(r[4]), int(r[5]), int(r[6], 16)
        lo, hi = GROUPS[kind]
        if last < first or last > head['passes'] or frame > head['frames'] or not lo <= cmd <= hi:
            raise BadLeg(f'line {n}: a last pass before the first, a pass or frame past the run\'s, or a command byte outside the kind\'s')
        rows[kind] = {'count': count, 'first_pass': first, 'last_pass': last, 'first_frame': frame, 'first_cmd': cmd}
    return head, rows


def cross_check(head, rows, fbhead):
    """The reasons the table's counts are not the two other counters' (fbhead: the framebuffer census's head, or None)."""
    n = {k: rows[k]['count'] for k in KINDS}
    why = []
    if head['heard'] == 0:
        why.append('the census heard no command (no renderer was installed in this run)')
    if head['heard'] != head['gpu']:
        why.append(f"heard {head['heard']} commands, the software GPU counted {head['gpu']} (somebody else held the tap)")
    own = (('polygon', n['polygon'], 'gpu_polygons'), ('line + polyline', n['line'] + n['polyline'], 'gpu_lines'),
           ('rectangle', n['rectangle'], 'gpu_rects'), ('fill', n['fill'], 'gpu_fills'),
           ('copy + upload + read', n['copy'] + n['upload'] + n['read'], 'gpu_transfers'))
    for what, got, key in own:
        if got != head[key]:
            why.append(f'{what}: {got}, the software GPU counted {head[key]}')
    if fbhead is not None:
        other = (('commands heard', head['heard'], 'commands'), ('frames', head['frames'], 'frames'), ('fill', n['fill'], 'fills'),
                 ('upload', n['upload'], 'uploads'), ('copy', n['copy'], 'copies'), ('read', n['read'], 'reads'))
        for what, got, key in other:
            if got != fbhead[key]:
                why.append(f'{what}: {got}, the framebuffer census counted {fbhead[key]}')
    for a, b in (('dither-polygon', 'polygon'), ('window-polygon', 'polygon'), ('window-rectangle', 'rectangle')):
        if n[a] > n[b]:
            why.append(f'{a}: {n[a]}, more than the {n[b]} of {b}')
    if n['dither-line'] > n['line'] + n['polyline']:
        why.append(f"dither-line: {n['dither-line']}, more than the lines")
    if n['line-inside'] > n['line'] + n['polyline']:
        why.append(f"line-inside: {n['line-inside']}, more than the lines")
    return why


def expected_runs(a):
    """[(run name, table path, framebuffer-census table path)] and the folders they live in."""
    runs, folders = [], []
    if a.legs:
        legs = Path(a.legs)
        if not legs.is_dir():
            raise fb.SetupError(f'{legs}: no such folder')
        folders.append(legs)
        runs += [(i, legs / (i + SUFFIX), legs / (i + FB_SUFFIX)) for i in fb.manifest_ids(a.config)]
    if a.stages:
        stages = Path(a.stages)
        if not stages.is_dir():
            raise fb.SetupError(f'{stages}: no such folder')
        for n in sorted(fb.stage_ids(a.overlays)):
            d = stages / f'ss{n}'
            folders.append(d)
            runs.append((f'stage-{n}', d / ('run' + SUFFIX), d / ('run' + FB_SUFFIX)))
    return runs, folders


def merge(runs, folders):
    """-> ({run: (head, rows)} of the clean runs in order, gap lines)."""
    clean, gaps = {}, []
    named = {table for _, table, _ in runs}
    owner = {path: name for name, table, fbtable in runs for path in (table, fbtable)}
    partial = set()     # the runs with a left-over temporary file: whatever tables they have are an earlier run's, or half a run's
    for folder in folders:
        if not folder.is_dir():
            continue
        for p in sorted(folder.iterdir()):
            if p.name.endswith(tuple(s + '.tmp' for s in TABLES)):
                name = owner.get(p.with_name(p.name[:-len('.tmp')]))
                partial.add(name)
                gaps.append(f'{p}: a half-written table' if name is None else
                            f'{name}: {p}: a half-written table (a publication that did not end; the run is not counted)')
            elif p.name.endswith(SUFFIX) and p not in named:
                gaps.append(f'{p}: a table no expected run names')
    for name, table, fbtable in runs:
        if name in partial:
            continue        # its GAP line is above
        if not table.is_file():
            gaps.append(f'{name}: no table {table}')
            continue
        try:
            head, rows = read_leg(table)
        except BadLeg as e:
            gaps.append(f'{name}: {table}: {e}')
            continue
        try:
            fbhead, _ = fb.read_leg(fbtable)
        except fb.BadLeg as e:
            gaps.append(f'{name}: the framebuffer census of the same run, {fbtable}: {e}')
            continue
        # the two tables are of one run of the game: the same mark, or one of them is what an earlier run left under the name
        # (the class census never replaces a table, the framebuffer census does: m7-shadowscope20a r1 review, finding 1)
        try:
            fbmark = fb_run_mark(fbtable)
        except BadLeg as e:
            gaps.append(f'{name}: the framebuffer census of the same run, {fbtable}: {e}')
            continue
        if fbmark != head['run']:
            gaps.append(f"{name}: {table}: run mark {head['run']}, the framebuffer census's table {fbtable} has {fbmark}: "
                        'the two tables are not of one run (a run into a folder that held a table)')
            continue
        why = cross_check(head, rows, fbhead)
        if why:
            gaps += [f'{name}: {table}: {w}' for w in why]
            continue
        clean[name] = (head, rows)
    return clean, gaps


def summary(clean):
    """[(kind, runs holding it, commands, shortest run or None, its first pass, its first command byte)]"""
    out = []
    for kind in KINDS:
        held = [(rows[kind]['first_pass'], i, name) for i, (name, (_, rows)) in enumerate(clean.items()) if rows[kind]['count']]
        total = sum(rows[kind]['count'] for _, rows in clean.values())
        if held:
            first, _, name = min(held)
            out.append((kind, len(held), total, name, first, clean[name][1][kind]['first_cmd']))
        else:
            out.append((kind, 0, 0, None, None, None))
    return out


def main(argv=None):
    ap = argparse.ArgumentParser(description='Merge the class-census tables of pc_game runs and name the shortest run per kind of drawing.')
    sub = ap.add_subparsers(dest='cmd', required=True)
    m = sub.add_parser('merge')
    m.add_argument('--legs')
    m.add_argument('--config')
    m.add_argument('--stages')
    m.add_argument('--overlays')
    m.add_argument('--out')
    a = ap.parse_args(argv)
    try:
        if bool(a.legs) != bool(a.config) or bool(a.stages) != bool(a.overlays) or not (a.legs or a.stages):
            raise fb.SetupError('give --legs DIR --config MANIFEST, --stages DIR --overlays YAML, or both pairs')
        runs, folders = expected_runs(a)
    except fb.SetupError as e:
        print(f'vk-classcensus: error: {e}', file=sys.stderr)
        return 2
    clean, gaps = merge(runs, folders)
    rows = summary(clean)
    passes = sum(head['passes'] for head, _ in clean.values())
    lines = []
    for kind, held, total, name, first, cmd in rows:
        if name is None:
            lines.append(f'{kind}: NOT SEEN in {len(clean)} runs, {passes} passes')
        else:
            lines.append(f'{kind}: {held} runs, {total} commands; shortest: {name} at pass {first} (first command {cmd:02X}h)')
    lines += [f'GAP: {g}' for g in gaps]
    seen = sum(1 for r in rows if r[3] is not None)
    lines.append(f'vk-classcensus: {len(clean)} of {len(runs)} runs, {seen} of {len(KINDS)} kinds seen, {len(gaps)} gaps')
    text = '\n'.join(lines) + '\n'
    if a.out:
        try:
            Path(a.out).write_text(text)
        except OSError as e:
            print(f'vk-classcensus: error: cannot write {a.out} ({e.__class__.__name__})', file=sys.stderr)
            return 2
    sys.stdout.write(text)
    return 1 if gaps else 0


if __name__ == '__main__':
    sys.exit(main())
