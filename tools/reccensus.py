"""F04 inventory for the 1.0.1 source snapshot. Run after ninja, from the root.

No preprocessor or call-graph inference. Read both arms and keep physical line
identities. The input dialect is the recorded tree (including comments), not
arbitrary C. tablecheck supplies the project's ELF and function readers.
"""
import argparse
import hashlib
import random
import re
import sys
from collections import Counter, defaultdict
from dataclasses import dataclass
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import tablecheck as tc  # noqa: E402

CLASSES = ('kind', 'pair', 'other', 'script', 'scratch', 'UNKNOWN')
POOLS = ('20', '40', '60', '80', 'C0', 'E0')
STAGES = [f'st{i:02x}' for i in range(31)]
STORE = re.compile(r'SCRATCHPAD\(0x(58|5C|60|64|68|6C)\)\) = PS1_A\(&?(\w+)\)')
CALL = re.compile(r'\bPS1_(?:SET|GET|COPY)_\w+\s*\(')
LAYOUT = re.compile(r'\bPS1_LAYOUT\(\s*(\w+)\s*,')
MASK = re.compile(r'/\*.*?\*/|//[^\n]*|"(?:\\.|[^"\\])*"|\'(?:\\.|[^\'\\])*\'', re.S)
PARAM = re.compile(r'\(\s*(?:const\s+)?(\w+)\s*\*\s*(\w+)\s*[,)]')
OFFSET = re.compile(r'\(u8 \*\)(\w+) \+ (0x[\da-fA-F]+)\b')
PAIR = re.compile(r'\*\((u16|s16|u32|s32) \*\)&(\w+)->(state|anim_id|f15C)\b')
HEAD = {'state': 'f0B', 'anim_id': 'prev_anim_id', 'f15C': 'f15E', 'fBC': 'fBE', 'vel_x': 'vel_y'}
# STG_REC_0C4_GENERIC, STG_REC_180_GENERIC and the tail from STG_REC_308
# through sizeof(StgRec). Bounds describe storage, not a proven member type.
REGIONS = ((0xC4, 0xCC), (0x180, 0x2C8), (0x308, 0x574))


@dataclass(frozen=True, order=True)
class Site:
    path: str
    line: int
    column: int
    owner: str
    form: str
    group: str
    text: str
    reason: str = ''


def unknown_reason(code, param, local, byte_locals):
    if not code.strip():
        return 'prose'
    offsets = OFFSET.findall(code)
    if len(offsets) > 1 or ('SCRATCHPAD(' in code and (offsets or '->' in code)):
        return 'mixed'
    if len(offsets) == 1:
        var, off = offsets[0]
        if param == ('StgRec', var):
            n = int(off, 16)
            # Keep the shared head's smaller replaceable views separate.
            for lo, hi in ((0, 0x2C), (0x2C, 0x38), (0x38, 0x48), (0x48, 0x4C),
                           (0x4C, 0x90), (0x90, 0xAC), (0xAC, 0xC4),
                           (0xCC, 0x180), (0x2C8, 0x308)):
                if lo <= n < hi:
                    return f'incoming-{lo:X}-{hi-1:X}'
            return 'incoming-other'
        if var in local:
            return 'local-offset'
        return 'other-offset'
    if any(m[1] in byte_locals for m in re.finditer(
            r'\b(\w+)\s*(?:\+\s*|\[\s*)(?:0[xX][\da-fA-F]+|\d+)\b', code)):
        return 'byte-local'
    bases = set(re.findall(r'(\w+)->', code))
    if len(bases) > 1:
        return 'mixed'
    if bases & local:
        return 'local-member'
    if param and bases == {param[1]}:
        return 'incoming-member'
    return 'unresolved'


def classify(line, code, param, form):
    """Require a direct witness. Do not propagate names through assignments."""
    if form != 'tag':
        if code.startswith(('PS1_SET_SCRATCH', 'PS1_GET_SCRATCH', 'PS1_COPY_SCRATCH')):
            return 'scratch'
        m = re.match(r'PS1_\w+\(\s*(\w+)->(\w+),\s*(\w+)->(\w+)\b', code)
        if m and param == ('StgRec', m[1]) and m[1] == m[3] and HEAD.get(m[2]) == m[4]:
            return 'pair'
        return 'UNKNOWN'
    if line.count('PS1-layout') != 1:
        return 'UNKNOWN'
    if 'PS1-layout: script byte stream' in line or "entry walks the script's byte pairs" in line:
        return 'script'
    if 'SCRATCHPAD(' in code:
        return 'UNKNOWN' if OFFSET.search(code) or '->' in code else 'scratch'
    offsets = OFFSET.findall(code)
    if 'PS1-layout: word over f44/f46' in line and ('->w44' in code or '+ 0x44)' in code):
        return 'pair'
    if len(offsets) == 1:
        var, off = offsets[0]
        if param == ('StgRec', var) and any(lo <= int(off, 16) < hi for lo, hi in REGIONS):
            return 'kind'
        if param in [('PL_WORK', var), ('SceneRec', var), ('TitleCtl', var)]:
            return 'other'
    pair = PAIR.search(code)
    if pair and param == ('StgRec', pair[2]) and pair[1][1:] == ('32' if pair[3] == 'f15C' else '16'):
        return 'pair'
    if re.search(r'PS1_P\(u8, \*PS1_P\(u32, (?:D_80098844|Stage_class_40_kind_table) \+ \w+->f02 \* 4\)\)\[', code):
        return 'other'
    if not offsets and code.count('->') == 1 and re.search(
            r'\(\((?:SceneRec|TitleCtl|PL_WORK) \*\)\w+\)->', code):
        return 'other'
    return 'UNKNOWN'


def local_tables(block, name):
    """Accept only plain indexed loads on every arm, including initializers."""
    writes = re.finditer(r'\b' + name + r'\s*([+\-*/%&|^]?=)(?!=)', block)
    names = set()
    for write in writes:
        load = re.match(r'\s*(\w+)\s*\[(?:[^;\[\]]|\[[^;\[\]]+\])+\]\s*;', block[write.end():])
        if write[1] != '=' or not load:
            return ''
        names.add(load[1])
    return ','.join(sorted(names))


def indexed_calls(block, bases, locals_called=None):
    """Account even for unsupported spellings. Defer gaps until we know ownership."""
    for start in re.finditer(r'\bPS1_FN\s*\(', block):
        depth = 1
        for end in range(start.end(), len(block)):
            depth += (block[end] == '(') - (block[end] == ')')
            if not depth or block[end] == ';':
                break
        expr = block[start.end():end].partition(',')[2].strip()
        table = re.fullmatch(r'(\w+)\s*\[.+\]', expr, re.S)
        if not table:
            table = re.fullmatch(r'PS1_P\(u32, (\w+)\[\w+->f03\]\)\[\w+->f08\]', expr)
        names = table[1] if table else ''
        if re.fullmatch(r'[A-Za-z_]\w*', expr):
            names = local_tables(block, expr)
        tail = block[end+1:].lstrip()
        use = None
        if tail.startswith(';'):
            assignment = re.search(r'\b(\w+)\s*=\s*$', block[:start.start()])
            if assignment:
                uses = list(re.finditer(r'\b' + assignment[1] + r'\s*\(', tail))
                if len(uses) == 1:
                    use = len(block) - len(tail) + uses[0].start()
                    tail = tail[uses[0].end()-1:]
        # A byte view may wrap a parenthesized record view, or vice versa.
        arg = re.match(r'\(\s*(?:\(\w+\s*\*\)\s*)*(\()?(?:\(\w+\s*\*\)\s*)*'
                       r'(\w+)(?(1)\))\s*[,)]', tail)
        if not depth and expr.lstrip('( \t\n').startswith('PS1_P(') and not names and not re.search(r'\w+\s*\[', expr):
            yield start.start(), expr, 'computed'
        elif depth or not names or not arg or not bases:
            yield start.start(), expr, 'GAP'
        else:
            action = 'follow' if arg[2] in bases else 'other-object'
            if use is not None and locals_called is not None:
                locals_called[use] = ('local:' + assignment[1], action)
            yield start.start(), names, action


def scan(path, text, layouts, tables, ledger=None):
    raw = text.split('\n')
    clean = MASK.sub(lambda m: re.sub(r'[^\n]', ' ', m[0]), text).split('\n')
    owners, views = {}, defaultdict(set)
    for name, first, last in tc._function_spans(clean):
        if last >= len(raw):
            raise ValueError(f'{path}:{first+1} unterminated {name}')
        block = '\n'.join(clean[first:last+1])
        p = PARAM.search(block.partition('{')[0])
        param = p.groups() if p else None
        bases = set()
        if param:
            typ, var = param
            bases = {var}
            # Walk declarations in order: hdr -> byte view -> record view.
            for alias in re.finditer(r'\b(\w+) \*(\w+) = (?:\(\w+ \*\))?(\w+);', block):
                if alias[3] in bases and not re.search(r'\b' + alias[2] + r'\s*=(?!=)', block[alias.end():]):
                    bases.add(alias[2])
                    if alias[1] == 'StgRec':
                        param = ('StgRec', alias[2])
            # Local macro immediately above the definition in st05/stage_objects.c.
            if (path.parent.name, name) == ('st05', 'Stg_eighth_scale_actor_frame_update'):
                bases.add('OBJ')
            casts = re.findall(r'\(\s*(\w+)\s*\*\s*\)\s*(\w+)\b', block)
            views[name].update(({typ} | {t for t, v in casts if v in bases}) & layouts)
        key = path.parent.name, name
        locals_called = {}
        for pos, table, action in indexed_calls(block, bases, locals_called):
            if action == 'follow':
                tables[key].update(table.split(','))
            if ledger is not None:
                ledger[key].append((str(path), first+1+block.count('\n', 0, pos), table, action))
        if ledger is not None:
            for pos, (local_name, action) in locals_called.items():
                ledger[key].append((str(path), first+1+block.count('\n', 0, pos), local_name, action))
        local = set(re.findall(r'^\s*\w+\s+\*(\w+)\s*[=;]', block.partition('{')[2], re.M)) - bases
        byte_locals = set(re.findall(
            r'^\s*(?:const\s+)?(?:[us]8|[us]?int8|(?:unsigned |signed )?char)\s*\*\s*(\w+)\s*[=;]',
            block.partition('{')[2], re.M))
        for i in range(first, last+1):
            owners[i] = name, param, local, byte_locals
    sites = []
    for i, (line, code) in enumerate(zip(raw, clean)):
        owner, param, local, byte_locals = owners.get(i, ('-', None, set(), set()))
        tokens = [(m.start(), m[0].rstrip(' (')) for m in CALL.finditer(code)]
        if 'PS1-layout' in line:
            tokens.append((line.index('PS1-layout'), 'tag'))
        for pos, form in sorted(tokens):
            group = classify(line, code if form == 'tag' else code[pos:], param, form)
            reason = ''
            if group == 'UNKNOWN':
                reason = ('multiple-tags' if form == 'tag' and line.count('PS1-layout') > 1
                          else unknown_reason(code, param, local, byte_locals))
            sites.append(Site(str(path), i+1, pos+1, owner, form, group, line.strip(), reason))
    return sites, views, {owner[0] for owner in owners.values()}


def check_counts(text, sites):
    # Plain text oracle, independent of masking, function boundaries and CALL.
    expected = Counter()
    for i, line in enumerate(text.splitlines(), 1):
        if 'PS1-layout' in line:
            expected[i, 'tag'] = 1
        # In the pinned sources invocations have an adjacent '('. Prose
        # such as "PS1_GET_S8_SCALAR (docs/...)" does not.
        for token in re.findall(r'PS1_[A-Z0-9_]+(?=\()', line):
            if token.startswith(('PS1_SET_', 'PS1_GET_', 'PS1_COPY_')):
                expected[i, token] += 1
    if Counter((s.line, s.form) for s in sites) != expected or any(s.group not in CLASSES for s in sites):
        raise ValueError('plain text/site mismatch')


def totals(sites):
    counts = Counter(s.group for s in sites)
    return ' '.join(f'{key}={counts[key]}' for key in CLASSES) + f' total={len(sites)}'


def sample(sites):
    """Ten per available stratum, then fill unused places without replacement."""
    rng = random.Random(20261221)
    selected = []
    for group in CLASSES:
        pool = sorted(s for s in sites if s.group == group)
        selected.extend(rng.sample(pool, min(len(pool), 10)))
    selected.extend(rng.sample(sorted(set(sites) - set(selected)), 60 - len(selected)))
    return selected


def render(rows, sites, views, mode, calls=()):
    index = defaultdict(list)
    for site in sites:
        unit = Path(site.path).parent.name
        index[unit, site.owner].append(site)
    selected = set()
    by_unit = defaultdict(set)
    for (unit, pool, kind), functions in sorted(rows.items()):
        for source, fn in functions:
            selected.update(index[source, fn])
            by_unit[unit].update(index[source, fn])
    if mode == 'sample':
        for s in sample(selected):
            print(s.group, s.reason, f'{s.path}:{s.line}:{s.column}', s.owner, s.text)
        return
    if mode == 'inventory':
        for call in calls:
            print('CALL', *call, sep='\t')
        for key, functions in sorted(rows.items()):
            unit, pool, kind = key
            if not functions:
                print('EMPTY', unit, pool, f'{kind:02X}')
            for source, fn in functions:
                types = ','.join(sorted(views[source, fn])) or '?'
                print('HANDLER', unit, pool, f'{kind:02X}', source, fn, types)
        for site in sorted(sites):
            print('SITE' if site in selected else 'OUTSIDE', site.path, site.line,
                  site.column, site.owner, site.form, site.group, site.reason, site.text, sep='\t')
    print('CALLS', sorted(Counter(c[-1] for c in calls).items()))
    for label, group in [('ALL', sites), ('HANDLERS', selected), ('OUTSIDE', set(sites) - selected)]:
        print(label, totals(group))
        print(label, 'UNKNOWN reasons', sorted(Counter(s.reason for s in group if s.group == 'UNKNOWN').items()))
        tags = [s for s in group if s.form == 'tag']
        exact = sum('/* PS1-layout */' in s.text for s in tags)
        print(label, f'tags={len(tags)} literal={exact}', *(f'{op}=' + str(sum(
            s.form.startswith('PS1_' + op + '_') for s in group)) for op in ('SET', 'GET', 'COPY')))
    print('BEGIN F04')
    print('| Overlay | Pool/kinds | Unique sites | UNKNOWN | UNKNOWN % |')
    print('|---|---:|---:|---:|---:|')
    for unit in STAGES + ['All']:
        group = selected if unit == 'All' else by_unit[unit]
        n = sum(1 for k in rows if unit == 'All' or k[0] == unit)
        unknown = sum(s.group == 'UNKNOWN' for s in group)
        pct = f'{100*unknown/len(group):.1f}' if group else '–'
        print(f'| {unit} | {n} | {len(group)} | {unknown} | {pct} |')
    print('\n### Breakdown by pool and kind\n')
    print('Hex kind followed by total/UNKNOWN. A bare kind has zero sites. '
          'Shared handlers count once per key here and once per overlay above.\n')
    print('| Overlay | Pool | Kinds |')
    print('|---|---|---|')
    buckets = defaultdict(list)
    for (unit, pool, kind), functions in sorted(rows.items()):
        group = {s for target in functions for s in index[target]}
        suffix = f'={len(group)}/{sum(s.group == "UNKNOWN" for s in group)}' if group else ''
        buckets[unit, pool].append(f'{kind:02X}{suffix}')
    for (unit, pool), values in buckets.items():
        print(f'| {unit} | {pool} | {" ".join(values)} |')
    print('END F04')


def read_sources(directory, suffix, expected):
    h = hashlib.sha256()
    files = {}
    for path in sorted(Path(directory).rglob(suffix)):
        data = path.read_bytes()
        h.update(str(path).encode()+b'\0'+data+b'\0')
        files[path] = data.decode()
    if not files or h.hexdigest() != expected:
        raise ValueError(f'{directory} missing or changed since 1.0.1, review input dialect ({h.hexdigest()})')
    return files


def roots(text):
    pairs = STORE.findall(text)
    if [slot for slot, _ in pairs] != ['58', '5C', '60', '64', '68', '6C']:
        raise ValueError(f'missing, repeated or reordered dispatch stores {pairs}')
    return [name for _, name in pairs]


def verify_rows(rows, definitions, expected):
    missing = set().union(*rows.values()) - definitions
    if missing:
        raise ValueError(f'unparsed handler(s) {sorted(missing)}')
    digest = hashlib.sha256(repr(sorted(rows.items())).encode()).hexdigest()
    if digest != expected:
        raise ValueError(f'dispatch membership changed since 1.0.1 ({digest})')


def verify_calls(rows, ledger, tables, expected):
    handlers = set().union(*rows.values())
    calls = []
    for key, entries in sorted(ledger.items()):
        for path, line, table, action in entries:
            if key not in handlers:
                action = 'outside'
            if action == 'GAP' or (action == 'follow' and not table.startswith('local:') and
                                   (key[0] == 'main' or not set(table.split(',')).issubset(tables.get(key, ())))):
                raise ValueError(f'{path}:{line} unparsed dispatch {key} {table}')
            if key[0] != 'main':
                calls.append((path, line, key[1], ' '.join(table.split()), action))
    edges = sorted((u, fn, table) for u, fn in handlers for table in tables.get((u, fn), ()))
    digest = hashlib.sha256(repr(edges).encode()).hexdigest()
    if digest != expected:
        raise ValueError(f'handler state tables changed ({len(edges)}, {digest})')
    return calls


def census():
    sources = read_sources('src/ovl', '*.c', OVL)
    sources.update(read_sources('src/main', '*.c', MAIN))
    headers = read_sources('include/ovl', '*.h', HEADERS)
    shared = set(LAYOUT.findall('\n'.join(headers.values()))) | {'StgRec', 'ObjHdr', 'PL_WORK', 'SceneRec'}
    units, tables = defaultdict(list), defaultdict(set)
    ledger = defaultdict(list)
    sites, views, definitions = [], defaultdict(set), set()
    for path, text in sources.items():
        unit = path.parent.name
        units[unit].append(text)
        found, types, names = scan(path, text, shared | set(LAYOUT.findall(text)), tables, ledger)
        try:
            check_counts(text, found)
        except ValueError as e:
            raise ValueError(f'{path} {e}') from e
        sites.extend(found)
        for fn in names:
            definitions.add((unit, fn))
            views[unit, fn].update(types[fn])
    main = tc.main_functions(Path('build/us/main.elf'))
    if not main:
        raise ValueError('missing main functions')
    rows = {}
    symbols = read_sources('config', 'symbols.*.txt', SYMBOLS)
    named = {name for p, text in symbols.items() if 'psyq' not in p.name
             for name, (_, func) in tc.symfile.parse(text).items() if not func}
    for unit in STAGES:
        f = tc.Facts(tc.Elf(f'build/us/ovl/{unit}.elf'), named, main)
        rows.update(dispatch(unit, f, roots('\n'.join(units[unit])), tables))
    calls = verify_calls(rows, ledger, tables, EDGES)
    verify_rows(rows, definitions, MEMBERSHIP)
    return rows, sites, views, calls


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('mode', choices=('sample', 'summary', 'inventory'), default='inventory', nargs='?')
    args = parser.parse_args()
    try:
        rows, sites, views, calls = census()
        render(rows, sites, views, args.mode, calls)
    except Exception as error:
        print(f'GAP: {type(error).__name__}: {error}', file=sys.stderr)
        return 1
    return 0


# Recorded independently before writing the scanner, MJS 261221-140555-b2ab40.
OVL = '153e3b0870c71b3af8bc99ab5b3fcdd0c08066bd6bc8279bf631f2d7f5b3f196'
MAIN = '3f65aaf3aeaf20bda99829c6c4f7c15d1be29a6c76bba744526b1897e8b5eb7b'
HEADERS = 'ba0c3e66b8532d5a3602b78ce4adb4ca711aa1c83f5a62a58baf0f09da721c8f'
# Config recorded in MJS 261221-143641-6fc210.
SYMBOLS = 'f732c981a521deab67ab545f3e85f81efe922f207e7981910009987b14acb0ee'
# Separate discovery (261221-164754-dea744) plus ten reviewed local-load edges
# (261221-213424-332174), shared ELF traversal.
EDGES = "af42bef410f969fd75606bd83d9565f376ac915ae41ff1ffb2bbcae870986379"
MEMBERSHIP = "c74b0001ea7773133360d08c4029729c6887876e1fa71cd30ecba2c1126295b6"
WIDTHS = [
    (56,9,12,16,34,9), (16,1,1,1,33,1), (40,8,1,9,7,14), (101,1,32,9,21,57),
    (96,1,45,1,23,48), (80,10,48,12,5,51), (79,14,48,13,9,32), (44,12,1,14,5,21),
    (104,1,48,12,19,58), (68,3,20,16,34,48), (80,12,48,16,14,19), (51,13,33,26,13,22),
    (80,1,47,16,1,41), (86,15,38,22,5,29), (64,7,48,25,34,48), (96,7,18,1,1,22),
    (99,7,47,16,1,41), (67,7,48,16,16,41), (99,7,21,6,1,33), (104,18,20,20,34,48),
    (80,24,48,32,34,48), (97,12,1,1,5,1), (40,7,1,7,5,1), (104,19,48,27,28,1),
    (11,7,1,15,12,28), (100,12,18,32,1,32), (94,23,56,34,34,60), (101,7,21,1,29,16),
    (80,5,1,14,1,35), (104,24,10,16,34,56), (93,7,57,35,7,43),
]


def words(f, addr, width=None):
    c = f.container_of(addr)
    if not c or c[1] or addr % 4 or c[2] % 4 or not 0 < c[2]-addr <= 1024:
        raise ValueError(f'unbounded table at {addr:#x} {c}')
    if width is not None and c[2]-addr != 4*width:
        raise ValueError(f'wrong extent {c}, expected {width} words')
    return [f.words[i] for i in range(addr, c[2], 4)]


# Probe 261221-142948-b873f7. These symbol spans include unrelated data.
# Require the exact span and split, never truncate at a bad target.
SPLITS = {
    'St01_title_sprite_handlers': (66, 2),
    'St05_shadow_and_hit_actor_states': (5, 2),
    'St05_sprite_drop_states': (4, 3),
    'St06_homing_shot_states': (4, 3),
    'St06_shadow_and_hit_actor_states': (5, 2),
    'St09_squash_object_states': (7, 6),
}
EMPTY = ({(s, '20', 0x1D) for s in ('st0e', 'st0f', 'st14', 'st16')}
         | {(s, '20', 0x1C) for s in ('st10', 'st11')}
         | {(s, '40', 6) for s in ('st0e', 'st0f', 'st10', 'st11', 'st12', 'st13', 'st14')})


def state_words(f, target, table):
    if (target, table) == (('st0b', 'Stg_update_multi_part_actor'), 'handlers'):
        table = 'St0b_turret_sweep_handlers'
    if (target, table) == (('st1a', 'MainGate_dispatch_actor_track_cue'), 'cue_table'):
        table = 'St1a_actor_track_cue_handlers'
    if (target, table) == (('st1b', 'Stg_variant_state_dispatch'), 'handlers'):
        table = 'St1b_tile_variant_state_rows'
    if table in {'St03_tile_variant_state_rows', 'St13_tile_variant_state_rows', 'St1b_tile_variant_state_rows'}:
        base = f.sym_value[table]
        variants = words(f, base, 11)
        if variants[:3] != [base-20, base-12, base-20] or any(v in f.words for v in variants[3:]):
            raise ValueError(f'changed variant rows {table}')
        return words(f, base-20, 2) + words(f, base-12, 3)
    if table == 'St1a_script_actor_variant_cue_tables':
        return [v for addr in words(f, f.sym_value[table], 2) for v in words(f, addr, 2)]
    if table == 'St18_type_0E_child_states':
        # docs/naming/st18.md identifies three entries. The next symbol
        # starts 14 bytes after them, halfway through a word.
        base = f.sym_value[table]
        span = f.container_of(base)
        if base % 4 or not span or span[1:] != (0, base + 26):
            raise ValueError(f'changed child span {span}')
        values = [f.words[base + 4*i] for i in range(6)]
        if not all(values[:3]) or any(f.func_name(v) for v in values[3:]):
            raise ValueError(f'changed child targets {table}')
        return values[:3]
    if table in SPLITS:
        span, count = SPLITS[table]
        values = words(f, f.sym_value[table], span)
        if not all(values[:count]) or any(f.func_name(v) for v in values[count:]):
            raise ValueError(f'changed state span {table}')
        return values[:count]
    return words(f, f.sym_value[table])


def dispatch(unit, f, names, tables):
    def resolve(values):
        out = set()
        for value in values:
            if value:
                name = f.func_name(value)
                if not name:
                    raise ValueError(f'{unit} unknown target {value:#x}')
                out.add((unit if value in f.func_at else 'main', name))
        return out

    rows = {}
    for pool, name, width in zip(POOLS, names, WIDTHS[STAGES.index(unit)], strict=True):
        for k, value in enumerate(words(f, f.sym_value[name], width)):
            if not value:
                continue
            values = words(f, value) if pool in ('20', '40') else [value]
            direct = resolve(values)
            if not direct and not ((unit, pool, k) in EMPTY and values == [0]):
                raise ValueError(f'{unit} {pool} {k:X} unexpected empty subtable')
            pending = list(direct)
            while pending:
                target = pending.pop()
                if target[0] == unit:
                    for table in sorted(tables.get(target, ())):
                        new = resolve(state_words(f, target, table)) - direct
                        direct.update(new)
                        pending.extend(new)
            rows[unit, pool, k] = sorted(direct)
    return rows


if __name__ == '__main__':
    sys.exit(main())
