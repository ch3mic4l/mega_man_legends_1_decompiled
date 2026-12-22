#!/usr/bin/env python3
"""Census of the record-tail views in the FUNCTIONAL bodies (m7-rectype1).

    .venv/bin/python tools/recviews.py [--root DIR] [--tsv OUT] [--min-off HEX] [--base TYPE] [--unit UNIT] [--sites] [--kinds]

A record-tail view is a site in a FUNCTIONAL body (`#ifdef NON_MATCHING`, the asm arm `INCLUDE_ASM`) that reaches a record field
through a type the record does not give it there:
- `view`:  `(T *)((u8 *)rec + K)` with T a struct (a sub-record view at K);
- `cast`:  `*(T *)((u8 *)rec + K)` with T a scalar (a raw byte-offset access);
- `fcast`: `*(T *)&rec->fK` (a field read or written through another width);
- `raw`:   `(u8 *)rec + K` handed on or kept in a local (a raw sub-record address).
The base is the declared type of `rec` in the function (its parameters and locals, `T *rec`); a `u8 *` or unknown base counts as `?`.
Sites below `--min-off` (default 0x0) are dropped. One row per (function, kind, offset); the summary groups them by base type, then by
unit (each overlay's actors are their own kinds of the base: the kind byte `f02` selects the per-kind entry `D_80098844[f02]`), with
the offsets, the view types, function count and asm bytes. The file list is `tools/functriage.py`'s. The census reads only the C:
check each site before acting on it. `--kinds` prints the per-kind breakdown instead (see "The per-kind breakdown" below;
it reads the units' ELFs in build/us/ovl, so run `make` first). Exit 0.
"""
import argparse
import collections
import re
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import functriage  # noqa: E402

SCALARS = {'u8', 's8', 'u16', 's16', 'u32', 's32', 'int', 'char', 'short', 'long', 'uint8', 'sint8', 'uint16', 'sint16', 'uint32',
           'sint32', 'unsigned', 'signed'}
NUM = r'(0x[0-9A-Fa-f]+|\d+)'
VIEW_RE = re.compile(r'(\*\s*)?\(\s*(?:const\s+)?(\w+)\s*\*\s*\)\s*\(\s*\(\s*u8\s*\*\s*\)\s*(?:&\s*)?([\w.>\-]+?)\s*\+\s*' + NUM + r'\s*\)')
FCAST_RE = re.compile(r'\*\s*\(\s*(\w+)\s*\*\s*\)\s*&\s*\(?\s*(\w+)\s*->\s*f([0-9A-Fa-f]+)\b')
RAW_RE = re.compile(r'(?<![\w)])\(\s*u8\s*\*\s*\)\s*(\w+)\s*\+\s*' + NUM)
DECL_RE = re.compile(r'\b([A-Z]\w*|PL_WORK|u8|s8)\s*\*\s*(\w+)\s*[,;=)]')


def body_of(text, func):
    """The `#ifdef NON_MATCHING` arm that holds `func`'s INCLUDE_ASM in its #else arm."""
    lines = text.split('\n')
    i = 0
    while i < len(lines):
        if lines[i].startswith('#ifdef NON_MATCHING'):
            j = i + 1
            depth = 0
            while j < len(lines):
                s = lines[j]
                if s.startswith('#if'):
                    depth += 1
                elif s.startswith('#endif'):
                    if depth == 0:
                        break
                    depth -= 1
                elif s.startswith('#else') and depth == 0:
                    break
                j += 1
            k = j + 1
            while k < len(lines) and not lines[k].startswith('#endif'):
                k += 1
            if any(re.search(r'INCLUDE_ASM\(.*,\s*%s\)' % re.escape(func), x) for x in lines[j:k]):
                return '\n'.join(lines[i + 1:j])
            i = k
        i += 1
    return ''


def strip_comments(s):
    return re.sub(r'/\*.*?\*/', ' ', re.sub(r'//[^\n]*', '', s), flags=re.S)


def sites(body):
    """(form, base type, offset, view type) per site."""
    return [x[:4] for x in site_vars(body)]


def site_vars(body):
    """(form, base type, offset, view type, base variable) per site."""
    code = strip_comments(body)
    types = {}
    for t, v in DECL_RE.findall(code):
        types.setdefault(v, t)
    out = []
    spans = []
    for m in VIEW_RE.finditer(code):
        deref, t, base, off = m.groups()
        base = base.split('->')[0].split('.')[0]
        kind = 'cast' if (t in SCALARS or deref) else 'view'
        if t in SCALARS and not deref:
            kind = 'cast'   # a scalar pointer kept or handed on: still a raw byte-offset access
        out.append((kind, types.get(base, '?'), int(off, 0), t, base))
        spans.append(m.span())
    for m in FCAST_RE.finditer(code):
        t, base, off = m.groups()
        out.append(('fcast', types.get(base, '?'), int(off, 16), t, base))
    for m in RAW_RE.finditer(code):
        if any(a <= m.start() < b for a, b in spans):
            continue
        base, off = m.groups()
        out.append(('raw', types.get(base, '?'), int(off, 0), 'u8', base))
    return out


# --- The per-kind breakdown (--kinds, m7-rectype1fix) -------------------------------------------------------------------------
# A stage object's kind is its byte f02. The overlay's dispatchers index two scratchpad tables with it: SCRATCHPAD(0x60)[f02] is
# one handler per kind, SCRATCHPAD(0x58)[f02][f04] a state table per kind (st05 title_intro_raid_scenes.c Stg_run_queued_obj_slot_b). The unit's set-up stores
# both table addresses (read from the ELF by tablecheck's Facts). A site's selected kind comes, in this order, from:
#   store   `VAR->f02 = K` in the body (a slot the function creates);   guard  `VAR->f02 == K` / `!= K` in the body;
#   table   the site's base is the first parameter and the function sits in kind K's entry of a dispatch table;
#   arg     ... else a C call passes it as the first argument a variable that the calling body selects (store/guard);
#   caller  ... else every direct caller (a `jal`, or code that forms the function's address or the address of a table
#           holding it: lui plus addiu/ori/lw) has kinds (a table function, or up to 6 levels a
#           function whose callers all have kinds), and their kinds are taken;
#   fixture ... else the function's functest stores `f02 = K` into the record it passes;
#   hard    ... else the function's hard-doc row says `f02 = K` / `f02 == K` / `kind K`.
# Anything else is `?` (unresolved). A function whose sites select more than one kind (or a kind and `?`) is mixed: it is listed
# under each of its kinds with its whole size, and the base's total counts it once.
KIND_SLOTS = {0x1F800060: 'handler', 0x1F800058: 'state'}
SEL_STORE_RE = re.compile(r'\b(\w+)\s*->\s*f02\s*=(?!=)\s*' + NUM)
SEL_GUARD_RE = re.compile(r'\b(\w+)\s*->\s*f02\s*[!=]=\s*' + NUM)
FIX_RE = re.compile(r'(?:->|\.)\s*f02\s*=(?!=)\s*' + NUM)
HARD_RE = re.compile(r'\bf02\s*={1,2}\s*' + NUM + r'|\bkind\s+' + NUM, re.I)
PARAM_RE = re.compile(r'^\s*[\w\s]*?\b(\w+)\s*\(\s*(?:const\s+)?\w+\s*\*\s*(\w+)', re.M)


def dispatch_kinds(root, unit):
    """({function: {kind}} of the unit's dispatch tables, {function: {caller}} of its jal calls); ({}, {}) without an ELF."""
    elf_path = root / 'build' / 'us' / 'ovl' / ('%s.elf' % unit)
    if not elf_path.exists():
        return {}, {}
    import struct
    import tablecheck
    elf = tablecheck.Elf(elf_path)
    facts = tablecheck.Facts(elf)
    kinds = collections.defaultdict(set)

    def entries(start, stop):
        out, a = [], start
        while a < stop and a in facts.words:
            out.append(facts.words[a])
            a += 4
        return out

    def table_end(addr):
        c = facts.container_of(addr)
        return c[2] if c else addr
    for slot, what in KIND_SLOTS.items():
        for table, _ in facts.abs_stores.get(slot, ()):
            words = entries(table, table_end(table))
            if what == 'handler':
                for k, w in enumerate(words):
                    if facts.func_at.get(w):
                        kinds[facts.func_at[w]].add(k)
                continue
            starts = sorted({w for w in words if facts.is_ours(w) and not facts.in_code(w)})
            for k, w in enumerate(words):
                if w not in starts:
                    continue
                nxt = [x for x in starts if x > w]
                stop = min([table_end(w)] + nxt[:1])
                for e in entries(w, stop):
                    if facts.func_at.get(e):
                        kinds[facts.func_at[e]].add(k)
    callers = collections.defaultdict(set)
    refs = collections.defaultdict(set)    # a function whose address (or table of addresses) the code forms
    starts = sorted(facts.func_at)
    import bisect
    for name, addr, size, flags, body in elf.sections:
        if not (flags & 4) or body is None:
            continue
        hi, cur = {}, None
        for o in range(0, len(body) - 3, 4):
            w = struct.unpack_from('<I', body, o)[0]
            pc = addr + o
            i = bisect.bisect_right(starts, pc) - 1
            owner = facts.func_at[starts[i]] if i >= 0 else None
            if owner != cur:
                hi, cur = {}, owner
            op, rs, rt = w >> 26, (w >> 21) & 31, (w >> 16) & 31
            if op == 3:
                callee = facts.func_at.get((pc & 0xF0000000) | ((w & 0x3FFFFFF) << 2))
                if callee and owner:
                    callers[callee].add(owner)
                continue
            if op == 0x0F:                                   # lui
                hi[rt] = (w & 0xFFFF) << 16
                continue
            if op == 0 and (w & 63) == 0x21:                 # addu rd, rs, rt: a table base plus an index
                rd = (w >> 11) & 31
                h = hi.get(rs, hi.get(rt))
                if h is not None:
                    hi[rd] = h
                else:
                    hi.pop(rd, None)
                continue
            if op in (0x09, 0x0D, 0x23) and rs in hi and owner:   # addiu / ori / lw on a lui base: an address the code forms
                lo = w & 0xFFFF
                a = (hi[rs] | lo) if op == 0x0D else (hi[rs] + (lo - 0x10000 if lo & 0x8000 else lo)) & 0xFFFFFFFF
                if facts.func_at.get(a):
                    refs[facts.func_at[a]].add(owner)
                elif a in facts.words and not facts.in_code(a):
                    end = table_end(a)
                    for e in entries(a, end):
                        if facts.func_at.get(e):
                            refs[facts.func_at[e]].add(owner)
                if op != 0x23 or rt != rs:
                    hi.pop(rt, None)
    for f, owners in refs.items():
        callers[f] |= owners
    return dict(kinds), dict(callers)


def caller_kinds(tables, callers, depth=6):
    """{function: kinds} for functions outside the tables whose direct callers all have kinds (tables or, up to `depth` levels,
    inherited the same way)."""
    known = {f: set(k) for f, k in tables.items() if k}
    out = {}
    for _ in range(depth):
        grew = False
        for f, cs in callers.items():
            if f in known or not cs or f in cs:
                continue
            if all(c in known for c in cs):
                known[f] = set().union(*(known[c] for c in cs))
                out[f] = known[f]
                grew = True
        if not grew:
            break
    return out


_ARGS = {}
CALL_RE = re.compile(r'\b(\w+)\s*\(\s*(?:\(\s*\w+\s*\*\s*\)\s*)?(\w+)\s*[,)]')


def arg_kinds(root, unit):
    """{function: kinds} from the unit's C (every body, C or FUNCTIONAL): a call `G(var, ...)` whose first argument `var` the
    calling body selects (`var->f02 = K` or `var->f02 == K`)."""
    if unit in _ARGS:
        return _ARGS[unit]
    import tablecheck
    out = collections.defaultdict(set)
    for p in sorted((root / 'src' / 'ovl' / unit).glob('*.c')) if unit else ():
        for name, block in tablecheck.function_blocks(p.read_text(errors='replace')).items():
            code = strip_comments(block)
            sel = collections.defaultdict(set)
            for rx in (SEL_STORE_RE, SEL_GUARD_RE):
                for m in rx.finditer(code):
                    sel[m.group(1)].add(int(m.group(2), 0))
            if not sel:
                continue
            for m in CALL_RE.finditer(code):
                callee, var = m.groups()
                if var in sel and callee != name:
                    out[callee] |= sel[var]
    _ARGS[unit] = dict(out)
    return _ARGS[unit]


def function_kinds(root, unit, func, tables, inherited, hard_idx):
    """(set of kinds, source) for the record `func` is called with, or (set(), '?')."""
    if tables.get(func):
        return set(tables[func]), 'table'
    args = arg_kinds(root, unit)
    if args.get(func):
        return set(args[func]), 'arg'
    if inherited.get(func):
        return set(inherited[func]), 'caller'
    fix = sorted((root / 'src' / 'pc' / 'functest').glob('*%s*.c' % func))
    got = set()
    for f in fix:
        got |= {int(m.group(1), 0) for m in FIX_RE.finditer(strip_comments(f.read_text(errors='replace')))}
    if got:
        return got, 'fixture'
    if hard_idx is not None:
        for _, _, _, line in functriage.rows_for(hard_idx, unit, func):
            got |= {int(m.group(1) or m.group(2), 0) for m in HARD_RE.finditer(line)}
        if got:
            return got, 'hard'
    return set(), '?'


def resolve_sites(body, got, fkinds, fsource):
    """[(site, kinds, source)] for the sites `got` (site_vars tuples) of one body."""
    code = strip_comments(body)
    sel = collections.defaultdict(set)
    src = {}
    for rx, how in ((SEL_STORE_RE, 'store'), (SEL_GUARD_RE, 'guard')):
        for m in rx.finditer(code):
            if m.group(1) in src and src[m.group(1)] != how:
                continue
            sel[m.group(1)].add(int(m.group(2), 0))
            src[m.group(1)] = how
    pm = PARAM_RE.search(code)
    param = pm.group(2) if pm else None
    out = []
    for site in got:
        var = site[4]
        if var in sel:
            out.append((site, sel[var], src[var]))
        elif var == param and fkinds:
            out.append((site, fkinds, fsource))
        else:
            out.append((site, set(), '?'))
    return out


def kind_label(kinds):
    return 'f02=' + '|'.join('0x%02X' % k for k in sorted(kinds)) if kinds else 'f02=?'


def print_kinds(root, rows, base_filter=None):
    """The BASE-keyed per-kind breakdown: one line per (base, unit, selected kind)."""
    import subprocess
    try:
        rev = subprocess.run(['git', '-C', str(root), 'rev-parse', '--short=9', 'HEAD'], capture_output=True, text=True,
                             check=True).stdout.strip()
        dirty = subprocess.run(['git', '-C', str(root), 'status', '--porcelain', '--', 'src', 'include'], capture_output=True,
                               text=True).stdout.strip()
    except (OSError, subprocess.CalledProcessError):
        rev, dirty = '?', ''
    hard_idx = functriage.index_rows(functriage.hard_rows(root))
    unit_tables = {}
    # (base, unit, label) -> [sources Counter, offsets Counter, {func: size}]
    groups = collections.defaultdict(lambda: [collections.Counter(), collections.Counter(), {}])
    per_func = collections.defaultdict(set)   # (base, unit, func) -> labels
    sizes = {}
    for unit, rel, func, size, got, body in rows:
        if unit not in unit_tables:
            tables, callers = dispatch_kinds(root, unit)
            unit_tables[unit] = (tables, caller_kinds(tables, callers))
        tables, inherited = unit_tables[unit]
        fk, fs = function_kinds(root, unit, func, tables, inherited, hard_idx)
        for site, kinds, how in resolve_sites(body, got, fk, fs):
            base = site[1]
            label = kind_label(kinds)
            g = groups[(base, unit, label)]
            g[0][how] += 1
            g[1][site[2]] += 1
            g[2][func] = size
            per_func[(base, unit, func)].add(label)
            sizes[(base, unit, func)] = size
    print('recviews --kinds: BASE %s%s (per-kind breakdown of the FUNCTIONAL view sites; selector f02, sources: store/guard in '
          'the body, table/caller from the dispatch tables, fixture, hard)' % (rev, ' (src/include modified)' if dirty else ''))
    bases = sorted({k[0] for k in groups}, key=lambda b: (-sum(1 for x in sizes if x[0] == b), b))
    for base in bases:
        if base_filter and base != base_filter:
            continue
        fns = {k: v for k, v in sizes.items() if k[0] == base}
        mixed = {k: v for k, v in fns.items() if len(per_func[k]) > 1}
        unres = {k: v for k, v in fns.items() if per_func[k] == {'f02=?'}}
        print('%s: %d function(s), %d B (each once); %d mixed-kind function(s), %d B (listed under each kind); %d with no kind '
              'resolved, %d B' % (base, len(fns), sum(fns.values()), len(mixed), sum(mixed.values()), len(unres),
                                  sum(unres.values())))
        for (b, unit, label) in sorted(k for k in groups if k[0] == base):
            srcs, offs, fs = groups[(b, unit, label)]
            mixed_here = sorted(f for f in fs if len(per_func[(b, unit, f)]) > 1)
            print('  %-6s %-14s %3d fn %6d B  offs %s  by %s  fns %s%s' % (
                unit, label, len(fs), sum(fs.values()), ','.join('%X' % o for o in sorted(offs)),
                ','.join('%s=%d' % kv for kv in srcs.most_common()), ','.join(sorted(fs)),
                ('  mixed ' + ','.join(mixed_here)) if mixed_here else ''))
    return 0


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.split('\n')[0])
    ap.add_argument('--root', default=str(Path(__file__).resolve().parent.parent))
    ap.add_argument('--tsv')
    ap.add_argument('--min-off', default='0x0')
    ap.add_argument('--base')
    ap.add_argument('--unit')
    ap.add_argument('--sites', action='store_true', help='print one line per function with its sites')
    ap.add_argument('--kinds', action='store_true', help='the per-kind breakdown: base, unit, selected kind (f02), offsets, '
                    'functions and bytes, keyed by the revision it ran on')
    a = ap.parse_args(argv)
    root = Path(a.root)
    min_off = int(a.min_off, 0)
    rows = []
    texts = {}
    for rel, asmdir, func, _ in functriage.functional(root):
        unit = functriage.unit_of(rel)
        if a.unit and unit != a.unit:
            continue
        if rel not in texts:
            texts[rel] = (root / rel).read_text(errors='replace')
        body = body_of(texts[rel], func)
        got = [s for s in site_vars(body) if s[2] >= min_off and (not a.base or s[1] == a.base)]
        if got:
            rows.append((unit, rel, func, functriage.asm_size(root, asmdir, func), got, body))
    if a.kinds:
        return print_kinds(root, rows, a.base)
    rows = [(u, r, f, z, [x[:4] for x in g]) for u, r, f, z, g, _ in rows]
    by_base = collections.defaultdict(lambda: collections.defaultdict(lambda: [set(), 0, collections.Counter(), collections.Counter()]))
    funcs_base = collections.defaultdict(dict)
    for unit, rel, func, size, got in rows:
        for kind, base, off, t in got:
            g = by_base[base][unit]
            if func not in g[0]:
                g[0].add(func)
                g[1] += size
            g[2][off] += 1
            g[3]['%s:%s' % (kind, t)] += 1
            funcs_base[base][(unit, func)] = size
    if a.tsv:
        with open(a.tsv, 'w') as f:
            f.write('unit\tfile\tfunction\tasm_bytes\tsites\n')
            for unit, rel, func, size, got in rows:
                f.write('%s\t%s\t%s\t%d\t%s\n' % (unit, rel, func, size,
                        ' '.join('%s/%s@0x%X:%s' % (k, b, o, t) for k, b, o, t in got)))
    if a.sites:
        for unit, rel, func, size, got in rows:
            print('%s %s %d %s' % (unit, func, size, ' '.join('%s/%s@0x%X:%s' % (k, b, o, t) for k, b, o, t in got)))
        return 0
    total = {(u, f): s for u, _, f, s, _ in rows}
    print('recviews: %d FUNCTIONAL function(s), %d B, with a view site at or above 0x%X' % (len(total), sum(total.values()), min_off))
    for base in sorted(funcs_base, key=lambda b: -len(funcs_base[b])):
        fb = funcs_base[base]
        print('%s: %d function(s), %d B' % (base, len(fb), sum(fb.values())))
        for unit in sorted(by_base[base]):
            fs, size, offs, kinds = by_base[base][unit]
            print('  %-6s %3d fn %6d B  offs %s  forms %s' % (
                unit, len(fs), size, ','.join('%X' % o for o in sorted(offs)),
                ','.join('%s=%d' % kv for kv in kinds.most_common(4))))
    return 0


if __name__ == '__main__':
    sys.exit(main())
