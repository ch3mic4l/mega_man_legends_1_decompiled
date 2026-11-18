#!/usr/bin/env python3
"""Census of the record-tail views in the FUNCTIONAL bodies (m7-rectype1).

    .venv/bin/python tools/recviews.py [--root DIR] [--tsv OUT] [--min-off HEX] [--base TYPE] [--unit UNIT] [--sites]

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
check each site before acting on it. Exit 0.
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
        out.append((kind, types.get(base, '?'), int(off, 0), t))
        spans.append(m.span())
    for m in FCAST_RE.finditer(code):
        t, base, off = m.groups()
        out.append(('fcast', types.get(base, '?'), int(off, 16), t))
    for m in RAW_RE.finditer(code):
        if any(a <= m.start() < b for a, b in spans):
            continue
        base, off = m.groups()
        out.append(('raw', types.get(base, '?'), int(off, 0), 'u8'))
    return out


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.split('\n')[0])
    ap.add_argument('--root', default=str(Path(__file__).resolve().parent.parent))
    ap.add_argument('--tsv')
    ap.add_argument('--min-off', default='0x0')
    ap.add_argument('--base')
    ap.add_argument('--unit')
    ap.add_argument('--sites', action='store_true', help='print one line per function with its sites')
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
        got = [s for s in sites(body) if s[2] >= min_off and (not a.base or s[1] == a.base)]
        if got:
            rows.append((unit, rel, func, functriage.asm_size(root, asmdir, func), got))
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
