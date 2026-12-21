#!/usr/bin/env python3
"""The FUNCTIONAL census: every function whose PS1 build is INCLUDE_ASM under `#ifdef NON_MATCHING`, with its hard-doc history.

    .venv/bin/python tools/functriage.py [--out TSV] [--families JSON] [--since DATE] [--skip FILE] [--only U:F,...]
                                         [--measure [-j N]] [--inplace] [--root DIR]

One row per FUNCTIONAL function (`unit file function asm_bytes`, from the `#else` arm's INCLUDE_ASM and the asm header), then:
- `newest_row newest_date newest_fig`: the newest `docs/hard*.md` or `docs/hard/hard-m7-*.md` line naming the function (a line that names another unit just before
  the name is skipped), the doc's creation date (git), and its figure: "N lines" / "score N" as `N/sN`; a table row takes the first
  labelled result column (before, baseline, figure, lines, result, ...), normalised so, or its cell text (`2 (105), 24/20 B`).
- `blocker_class class_src`: keywords of the newest row that has any (rows on or after `--since` first): `refused-form:<kind>`,
  `codegen`, `setting`, `never-touch` (the `--skip` list: one `func` or `unit:func` per line, `#` comments) or `unclassified`.
- `rows_since retries_since`: the hard rows on or after `--since` (empty without it) that name it as their **subject** (`is_subject`):
  in a table row, the subject cell (the `function` column, else the first cell naming a function; every function there is a
  subject, so one row for two functions counts for both); in prose, no other function name (`FUNC_RE`: `func_XXXXXXXX` or a
  `type:func` name of `config/symbols.us.*.txt`) stands before it. A row about a twin or a sibling that mentions it is not counted,
  nor one that takes it off the list ("not counted", "off this list", "left ... alone", "skipped", "not tried"). A subject row of a
  function still FUNCTIONAL is a failed retry. `retries_since` lists them newest first as `doc:line@MM-DD(figure)`, joined by ` | `
  (a figure may hold spaces). `newest_row` is the newest subject row too (any mention when it has none).
  Known limit: keyword heuristics over free text, not a hard-doc parser; a hint for planning, not a gate.
- `family matching_sibling`: from `tools/families.py --json FILE` (`--families`; the tool takes about 25 s, so run it once and pass the
  file), the family's size and its first member that is MATCHING C here.
- With `--measure` (needs a built tree: `ninja`, `make expected`): `measured` is `tools/diff.py --nonmatching` on the FUNCTIONAL body
  (see verdict formats below) and `devices` the `tools/devicelint.py` rule ids of that body promoted alone (a scratch copy; the tree is not
  touched). A MATCH with no device is the first thing to try; a MATCH whose devices a newer ruling allows is the second.
- With `--inplace` (needs a built tree): `inplace` is the body measured in the linked build (`measure_inplace`): the wrapper
  removed in the real file, `ninja -k 0`, `tools/diff.py`, the file restored; one row at a time (about 3-10 s each), one
  `ninja` at the end. The scratch `--measure` figure can differ from it (relocations, jump targets: m7-functriage3).
  `error (wrapper not removed)`: no wrapper of the function could be removed (nothing built).
- Diff verdicts include `MATCH`, `N lines` and `no differing line, size …`. A fallback prefixes the verdict with `by-name `,
  appends the reason, and counts in the summary as by name only.
The keyword classes are a first sort only: check every site before a promotion (m7-functriage2 found most class lifts did not hold).
Summary counts go to stdout. Exit 0, 1 when the final `--inplace` restoration build fails (diagnostic on stderr, the TSV still
written), or 2 on a usage error.
"""
import argparse
import collections
import concurrent.futures
import json
import re
import subprocess
import sys
import tempfile
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import handasm  # noqa: E402

# FM8-R R4, the "hand-written assembly" tier (user 2026-11-30; restored by TAIL-Q2b, user 2026-12-15; the scratchpad pair joined
# by TAILPLAN-Q2c, user 2026-12-17): retain census rows, never compile promotion trials. The list is tools/handasm.py.
HAND_ASM = handasm.NAMES


def permanent_assembly(unit, name):
    return unit == 'main' and name in HAND_ASM


UNIT_RE = re.compile(r'\b(st[0-9a-f]{2}|shl_[0-9a-f]{2}|sup|main|logo)\b')
CLASSES = [
    ('one-use-pointer(D7)', r'D7|one-use pointer|survives? (a|the|one|two|2) calls?|held across'),
    ('carry-temp', r'carry'),
    ('frame-sibling', r'frame|gap|sibling'),
    ('F354-early-pointer', r'F354|early pointer|early-address|early address'),
    ('word-over-halfwords', r'cast (word )?store|D14|D16|f15C|computed.pair|four-field|word store'),
    ('do-while0', r'do \{ ?\} while|do-while'),
    ('scalar-extern-array', r'scalar extern'),
]
CODEGEN = r'lines? off|differing|score|regalloc|register|scheduling|permuter|delay slot|codegen|ptrorder'
SETTING = r'absolute_extern|D1 amendment|per-function setting|-fno-'


def functional(root):
    """(file, asm dir, function, line) for each INCLUDE_ASM in the #else arm of `#ifdef NON_MATCHING` (or the #if arm of #ifndef)."""
    out = []
    for p in sorted((root / 'src').rglob('*.c')):
        rel = p.relative_to(root).as_posix()
        if rel.startswith('src/pc/'):
            continue
        stack = []
        for ln, line in enumerate(p.read_text(errors='replace').splitlines(), 1):
            s = line.strip()
            if s.startswith('#if'):
                stack.append([s, False])
            elif s.startswith('#else') and stack:
                stack[-1][1] = True
            elif s.startswith('#endif') and stack:
                stack.pop()
            m = re.match(r'INCLUDE_ASM\("([^"]+)",\s*(\w+)\)', s)
            if m and stack:
                head, in_else = stack[-1]
                if (head.startswith('#ifdef NON_MATCHING') and in_else) or (head.startswith('#ifndef NON_MATCHING') and not in_else):
                    out.append((rel, m.group(1), m.group(2), ln))
    return out


def unit_of(rel):
    parts = rel.split('/')
    return parts[2] if parts[1] == 'ovl' else parts[1]


def objdiff_unit(rel):
    """The tools/diff.py --unit name of a source file: `st09/ground_objects`, `main/collide_moji_hud`."""
    return unit_of(rel) + '/' + Path(rel).stem


def asm_size(root, asmdir, name):
    try:
        with open(root / asmdir / (name + '.s')) as f:
            for line in f:
                m = re.search(r'nonmatching\s+\w+,\s*0x([0-9A-Fa-f]+)', line)
                if m:
                    return int(m.group(1), 16)
    except OSError:
        pass
    return 0


def doc_dates(root):
    """{docs/...md: creation date} from one git log (the first commit that added each file)."""
    r = subprocess.run(['git', '-C', str(root), 'log', '--diff-filter=A', '--format=@%cI', '--name-only', '--', 'docs'],
                       capture_output=True, text=True)
    out, date = {}, ''
    for line in r.stdout.splitlines() if r.returncode == 0 else []:
        if line.startswith('@'):
            date = line[1:17]
        elif line.strip():
            out[line.strip()] = date  # log is newest first: the last write is the oldest add
    return out


def hard_rows(root):
    dates = doc_dates(root)
    docs = sorted([*(root / 'docs').glob('hard*.md'),
                   *(root / 'docs/hard').glob('hard-m7-*.md')])
    # A directory move must not turn an old retry into a new one. Names are kept
    # by the hard-log migration; the oldest add at the original path is its date.
    return [(dates.get('docs/' + d.name, dates.get(d.relative_to(root).as_posix(), '')), d.relative_to(root).as_posix(),
             d.read_text(errors='replace').splitlines()) for d in docs]


NAME_RE = re.compile(r'\b[A-Za-z]\w*_\w*')
SEP_RE = re.compile(r'^\|[\s:|-]*-{3,}[\s:|-]*$')


def cells(line):
    """The cells of a Markdown table row (`| a | b |` -> ['a', 'b']), or None for a line that is no table row."""
    s = line.strip()
    if not s.startswith('|'):
        return None
    return [c.strip() for c in s.strip('|').split('|')]


def index_rows(docs):
    """{name: [(date, doc, line number, line, start, header)]} for every identifier-like name on a hard-doc line. `header` is the
    cell list of the table header above a table row (the line before its `|---|` separator), else None."""
    idx = collections.defaultdict(list)
    for date, doc, lines in docs:
        header = None
        for i, line in enumerate(lines, 1):
            if not line.strip().startswith('|'):
                header = None
            elif SEP_RE.match(line.strip()) and i >= 2:
                header = cells(lines[i - 2])
                continue
            for m in NAME_RE.finditer(line):
                idx[m.group(0)].append((date, doc, i, line, m.start(), header))
    return idx


FUNC_RE = re.compile(r'\bfunc_[0-9A-Fa-f]{8}\b')


def func_names(root):
    """Every `type:func` name in `config/symbols.us.*.txt` (the Capcom-style names; `func_XXXXXXXX` is matched by FUNC_RE)."""
    out = set()
    for p in sorted((root / 'config').glob('symbols.us.*.txt')):
        for line in p.read_text(errors='replace').splitlines():
            m = re.match(r'\s*(\w+)\s*=.*type:func', line)
            if m:
                out.add(m.group(1))
    return out


OFF_RE = re.compile(r'not counted|off (?:this|the|its) list|left out|skipped|left \S+(?: \S+){0,3} alone|not worked|not (?:re)?tried', re.I)
OFF_CELL_RE = re.compile(r'not counted|off (?:this|the|its) list|not worked|not (?:re)?tried|(?:^|[.;:(]\s*)(?:skipped|left out)\b', re.I)


def is_func(name, fnames):
    return bool(FUNC_RE.fullmatch(name)) or name in fnames


def is_subject(line, start, fnames, header=None):
    """True when the row at `start` is about this function, not a twin, a sibling or a skip.
    A table row: the name stands in the subject cell (the `function` column of `header`, else the first cell that names a
    function), and every function there is a subject (one row for several). Prose: no function name starts before it.
    A row that takes it off the list is no subject either: in prose the sentence around the name (`OFF_RE`: "not counted", "off
    this list", "left ... alone", "skipped"), in a table its subject cell (`OFF_RE`) or any cell (`OFF_CELL_RE`: "not tried",
    "not retried", a clause that starts "skipped", ...)."""
    row = cells(line)
    if row is not None:
        col = line.strip()[:start - (len(line) - len(line.lstrip()))].count('|') - 1
        if col < 0 or col >= len(row):
            return False
        subj = None
        if header:
            for k, h in enumerate(header):
                if re.match(r'(?:function|func)\b', h.replace('`', ''), re.I):
                    subj = k
                    break
        if subj is None:
            for k, c in enumerate(row):
                if any(is_func(m.group(0), fnames) for m in NAME_RE.finditer(c)):
                    subj = k
                    break
        return col == subj and not OFF_RE.search(row[col]) and not any(OFF_CELL_RE.search(c) for c in row)
    for m in NAME_RE.finditer(line[:start]):
        if is_func(m.group(0), fnames):
            return False
    a = max(line.rfind('. ', 0, start), line.rfind('; ', 0, start))
    b = [x for x in (line.find('. ', start), line.find('; ', start)) if x >= 0]
    return not OFF_RE.search(line[a + 1:min(b) if b else len(line)])


def rows_for(idx, unit, name, fnames=None):
    """Hard-doc lines naming `name`, newest doc first; a line whose nearest unit before the name is another unit is skipped.
    Each row is (date, doc, line number, line, subject, header): `subject` as `is_subject` (always True without `fnames`)."""
    res, seen = [], set()
    for date, doc, i, line, start, header in idx.get(name, ()):
        if (doc, i) in seen:
            continue
        before = UNIT_RE.findall(line[max(0, start - 40):start])
        if before and before[-1] != unit:
            continue
        if not before:
            units = set(UNIT_RE.findall(line))
            if len(units) == 1 and unit not in units:
                continue
        seen.add((doc, i))
        res.append((date, doc, i, line, fnames is None or is_subject(line, start, fnames, header), header))
    res.sort(key=lambda r: r[0], reverse=True)
    return res


def classify(text):
    for kind, pat in CLASSES:
        if re.search(pat, text, re.I):
            return 'refused-form:' + kind
    if re.search(SETTING, text):
        return 'setting'
    if re.search(CODEGEN, text, re.I):
        return 'codegen'
    return ''


FIG_COL_RE = re.compile(r'(?:before|baseline|figures?|lines|lines off|differing lines|result|measured)\b', re.I)


def figure(text, header=None):
    """The figure of a hard row: "N lines" and "score N" as `N/sN`. A table row under a header takes the first labelled
    result column (`FIG_COL_RE`: before, baseline, figure, lines, result, ...): that cell normalised the same way, or, when it
    holds neither form (`2 (105), 24/20 B`), the cell text itself (backticks dropped, spaces collapsed)."""
    row = cells(text) if header else None
    if row:
        for k, h in enumerate(header):
            if k < len(row) and FIG_COL_RE.match(h.replace('`', '')) and row[k]:
                return figure(row[k]) or ' '.join(row[k].replace('`', '').split())
    m = re.search(r'(\d+) (?:differing |asm )?lines?', text)
    s = re.search(r'score[ =:]*(\d+)', text, re.I)
    return (m.group(1) if m else '') + ('/s' + s.group(1) if s else '')


def strip_one(text, func):
    """The file text with `func`'s NON_MATCHING wrapper removed (its C kept, the INCLUDE_ASM arm dropped). Both forms the census
    accepts: `#ifdef NON_MATCHING` (C, `#else`, INCLUDE_ASM) and `#ifndef NON_MATCHING` (INCLUDE_ASM, `#else`, C). The wrapper's
    own `#else` / `#endif` are found at its directive depth, so a nested `#ifdef VERSION_PC ... #else ... #endif` inside the C
    arm stays whole (st02 `func_80103704`). A wrapper with an `#elif` of its own is not handled. Unchanged text when no wrapper of
    `func` is found (`wrapper_left` tells the caller)."""
    lines = text.split('\n')
    pat = re.compile(r'INCLUDE_ASM\(.*,\s*%s\)' % re.escape(func))
    for i, line in enumerate(lines):
        s = line.strip()
        if not (s.startswith('#ifdef NON_MATCHING') or s.startswith('#ifndef NON_MATCHING')):
            continue
        depth, j, k, elif_ = 0, None, None, False
        for n in range(i + 1, len(lines)):
            t = lines[n].strip()
            if t.startswith('#if'):
                depth += 1
            elif t.startswith('#endif'):
                if depth == 0:
                    k = n
                    break
                depth -= 1
            elif depth == 0 and t.startswith('#elif'):
                elif_ = True
            elif depth == 0 and t.startswith('#else') and j is None:
                j = n
        if k is None or elif_:
            continue
        first = lines[i + 1:(j if j is not None else k)]
        second = lines[j + 1:k] if j is not None else []
        asm, c = (second, first) if s.startswith('#ifdef') else (first, second)
        if any(pat.search(x) for x in asm):
            return '\n'.join(lines[:i] + c + lines[k + 1:])
    return text


def wrapper_left(text, func):
    """True when `func`'s INCLUDE_ASM is still in the text (strip_one found no wrapper it could remove)."""
    return re.search(r'INCLUDE_ASM\(.*,\s*%s\)' % re.escape(func), text) is not None


def verdict(out):
    """Read the final diff.py verdict, retaining the fallback tag and diagnostic for a by-name comparison."""
    lines = out.strip().splitlines()
    last = lines[-1] if lines else ''
    header, _, result = last.rpartition(': ')
    count = re.match(r'(\d+) differing lines?', result)
    if result == 'MATCH':
        meas = 'MATCH'
    elif count:
        meas = count.group(1) + ' lines'
    elif result.startswith('no differing line'):
        meas = result.split(' (score ', 1)[0]
    else:
        meas = 'error'
    if header.endswith('by name)'):
        why = next((x.strip() for x in lines[:-1] if x.startswith('diff: note:') and 'by name' in x),
                   'no usable linked ELF or original symbols')
        meas = 'by-name %s (%s)' % (meas, why.replace('\t', ' '))
    return meas


def measure(root, rel, name):
    py = sys.executable
    r = subprocess.run([py, 'tools/diff.py', '--nonmatching', '--unit', objdiff_unit(rel), name], cwd=root,
                       capture_output=True, text=True, timeout=300)
    meas = verdict(r.stderr + '\n' + r.stdout)
    with tempfile.TemporaryDirectory() as td:
        dst = Path(td) / unit_of(rel) / Path(rel).name
        dst.parent.mkdir(parents=True)
        dst.write_text(strip_one((root / rel).read_text(errors='replace'), name))
        d = subprocess.run([py, 'tools/devicelint.py', '--tree', td], cwd=root, capture_output=True, text=True, timeout=300)
    ids = sorted({m.group(1) for m in re.finditer(r': %s: \[(D\d+)' % re.escape(name), d.stdout)})
    return meas, ' '.join(ids)


def measure_inplace(root, rel, name, run=subprocess.run):
    """`inplace`: the FUNCTIONAL body as the PS1 build would compile it, in the linked build: the file with this one wrapper
    removed (`strip_one`), `ninja -k 0`, then `tools/diff.py` (no `--nonmatching`), so relocations, jump targets and the
    neighbours' layout are the real ones. See verdict(); ` (build failed)` is added when ninja failed (a compiler
    error leaves no fresh object, so the figure is the old one's; a link error leaves the object). The file is restored on
    every path (the caller rebuilds once at the end). One function at a time: it edits the shared tree."""
    path = Path(root) / rel
    orig = path.read_text(errors='replace')
    stripped = strip_one(orig, name)
    if wrapper_left(stripped, name):
        return 'error (wrapper not removed)'                  # nothing built: the PS1 build would still be the INCLUDE_ASM
    try:
        path.write_text(stripped)
        b = run(['nice', 'ninja', '-k', '0', '-j16'], cwd=root, capture_output=True, text=True, timeout=1800)
        r = run([sys.executable, 'tools/diff.py', '--unit', objdiff_unit(rel), name], cwd=root,
                capture_output=True, text=True, timeout=300)
    finally:
        path.write_text(orig)
    return verdict(r.stderr + '\n' + r.stdout) + (' (build failed)' if b.returncode != 0 else '')


def load_skip(path):
    if not path:
        return set()
    out = set()
    for line in Path(path).read_text().splitlines():
        line = line.split('#')[0].strip()
        if line:
            out.add(line)
    return out


def plain_c(root, units=('main', 'logo')):
    """(unit, function) of each function defined as plain C (no INCLUDE_ASM of that name anywhere in the unit) under `src/<unit>/`.
    The families export calls every main/LOGO member `MAIN` whatever its tier; this resolves it (an ASM-only or FUNCTIONAL member is
    not a MATCHING sibling)."""
    out = set()
    for unit in units:
        asm, defs = set(), set()
        for p in sorted((Path(root) / 'src' / unit).rglob('*.c')):
            for line in p.read_text(errors='replace').splitlines():
                m = re.match(r'\s*INCLUDE_ASM\("[^"]+",\s*(\w+)\)', line)
                if m:
                    asm.add(m.group(1))
                    continue
                m = re.match(r'(?:static\s+)?[A-Za-z_][\w\s\*]*?\b(\w+)\s*\([^;]*$', line)
                if m and not line.startswith((' ', '\t', '#')) and m.group(1) not in ('if', 'while', 'for', 'switch', 'return'):
                    defs.add(m.group(1))
        out |= {(unit, n) for n in defs - asm}
    return out


def families(path):
    if not path:
        return {}
    data = json.loads(Path(path).read_text())
    fams = data if isinstance(data, list) else data.get('families', [])
    return {(m['unit'], m['name']): f for f in fams for m in f['members']}


def census(root, since='', skip=(), fam_path='', only=None, do_measure=False, jobs=4, do_inplace=False, run=subprocess.run):
    fl = functional(root)
    if only:
        fl = [f for f in fl if (unit_of(f[0]) + ':' + f[2]) in only or f[2] in only]
    fset = {(unit_of(p), n) for p, _, n, _ in fl} if not only else {(unit_of(p), n) for p, _, n, _ in functional(root)}
    docs = index_rows(hard_rows(root))
    fnames = func_names(root) | {n for _, _, n, _ in fl}
    famof = families(fam_path)
    mainc = plain_c(root) if famof else set()
    rows = []
    for rel, asmdir, name, _ in fl:
        unit = unit_of(rel)
        rs = rows_for(docs, unit, name, fnames)
        subj = [r for r in rs if r[4]]
        newest = subj[0] if subj else (rs[0] if rs else None)
        recent = [r for r in subj if since and r[0] >= since]
        if permanent_assembly(unit, name) or name in skip or (unit + ':' + name) in skip:
            cls, src = 'never-touch', ''
        else:
            cls, src = 'unclassified', ''
            for pick in recent + [r for r in subj if r not in recent] + [r for r in rs if not r[4]]:
                c = classify(pick[3])
                if c:
                    cls, src = c, '%s:%d' % (pick[1], pick[2])
                    break
        fam, sib = '', ''
        f = famof.get((unit, name))
        if f:
            fam = 'x%d' % len(f['members'])
            for m in f['members']:
                key = (m['unit'], m['name'])
                if m['state'] == 'MAIN' and key not in mainc:
                    continue                                  # main/LOGO: only a plain C body counts (families.py tags every one MAIN)
                if key not in fset and m['state'] in ('MAIN', 'MATCHING', 'FUNCTIONAL'):
                    sib = '%s:%s' % (m['unit'], m['name'])
                    break
        rows.append(dict(unit=unit, file=rel, function=name, asm_bytes=asm_size(root, asmdir, name),
                         newest_row=('%s:%d' % (newest[1], newest[2]) if newest else ''),
                         newest_date=(newest[0] if newest else ''), newest_fig=(figure(newest[3], newest[5]) if newest else ''),
                         blocker_class=cls, class_src=src, rows_since=(str(len(recent)) if since else ''),
                         retries_since=' | '.join('%s:%d@%s(%s)' % (r[1], r[2], r[0][5:10], figure(r[3], r[5])) for r in recent),
                         family=fam, matching_sibling=sib))
    if do_measure:
        with concurrent.futures.ThreadPoolExecutor(max_workers=jobs) as ex:
            res = list(ex.map(lambda r: ('excluded FM8-R R4', '') if permanent_assembly(r['unit'], r['function'])
                              else measure(root, r['file'], r['function']), rows))
        for r, (meas, dev) in zip(rows, res):
            r['measured'], r['devices'] = meas, dev
    if do_inplace:
        failed = ''
        try:
            for r in rows:
                r['inplace'] = ('excluded FM8-R R4' if permanent_assembly(r['unit'], r['function'])
                                else measure_inplace(root, r['file'], r['function'], run))
        finally:
            rb = run(['nice', 'ninja', '-j16'], cwd=root, capture_output=True, text=True, timeout=1800)
            if rb.returncode != 0:
                tail = ((rb.stdout or '') + (rb.stderr or '')).strip().splitlines()[-5:]
                failed = 'restoration build (nice ninja -j16) exited %d: %s' % (rb.returncode, ' | '.join(tail))
                print('functriage: ' + failed, file=sys.stderr)
        if failed:
            raise RestoreBuildFailed(rows, failed)
    return rows


class RestoreBuildFailed(Exception):
    """The final rebuild after --inplace failed: the sources are restored, but the build may hold probe objects or no valid link."""

    def __init__(self, rows, message):
        super().__init__(message)
        self.rows = rows


def write_tsv(rows, path):
    cols = list(rows[0].keys()) if rows else ['unit', 'file', 'function']
    with open(path, 'w') as f:
        f.write('\t'.join(cols) + '\n')
        for r in rows:
            f.write('\t'.join(str(r[c]) for c in cols) + '\n')


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.split('\n')[0])
    ap.add_argument('--root', default='.')
    ap.add_argument('--out', help='TSV path (default: no file, summary only)')
    ap.add_argument('--families', help='tools/families.py --json output')
    ap.add_argument('--since', default='', help='YYYY-MM-DD: classify by the newest row on or after it; count rows since')
    ap.add_argument('--skip', help='file of never-touch names (func or unit:func per line)')
    ap.add_argument('--only', help='comma list of unit:func or func')
    ap.add_argument('--measure', action='store_true', help='diff.py --nonmatching + devicelint per function (slow)')
    ap.add_argument('--inplace', action='store_true', help='measure each body in the linked build (edits and restores each file; slow, sequential)')
    ap.add_argument('-j', type=int, default=4)
    a = ap.parse_args(argv)
    root = Path(a.root)
    if not (root / 'src').is_dir():
        print('functriage: no src/ under %s' % root, file=sys.stderr)
        return 2
    only = set(a.only.split(',')) if a.only else None
    restore_failed = ''
    try:
        rows = census(root, a.since, load_skip(a.skip), a.families, only, a.measure, a.j, a.inplace)
    except RestoreBuildFailed as e:
        rows, restore_failed = e.rows, str(e)
    if a.out:
        write_tsv(rows, a.out)
    print('functriage: %d FUNCTIONAL function(s)' % len(rows))
    for k, n in collections.Counter(r['blocker_class'] for r in rows).most_common():
        print('  %-40s %d' % (k, n))
    if a.measure:
        c = collections.Counter('MATCH' if r['measured'] == 'MATCH' else 'other' for r in rows)
        clean = sum(1 for r in rows if r['measured'] == 'MATCH' and not r['devices'])
        byname = sum(1 for r in rows if r['measured'].startswith('by-name '))
        print('functriage: measured %d MATCH as written (%d with no devicelint finding), %d not (%d of them by name only)'
              % (c['MATCH'], clean, c['other'], byname))
    if a.inplace:
        c = collections.Counter('MATCH' if r['inplace'] == 'MATCH' else 'other' for r in rows)
        byname = sum(1 for r in rows if r['inplace'].startswith('by-name '))
        print('functriage: in place %d MATCH, %d not (%d of them by name only)' % (c['MATCH'], c['other'], byname))
    if restore_failed:
        print('functriage: FAIL: %s; run `nice ninja -j16` (or make) before using the build' % restore_failed, file=sys.stderr)
        return 1
    return 0


if __name__ == '__main__':
    sys.exit(main())
