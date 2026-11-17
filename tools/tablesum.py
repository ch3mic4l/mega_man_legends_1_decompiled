#!/usr/bin/env python3
"""Totals against their tables (m7-retrolint3, retro 2026-11-17 proposal 2/3 class docs): a count or byte total that a report or a census doc
gives next to a table must be what the table's own rows sum to. Four forms are read, each from the text's structure, never from free prose:

  total row     a table row whose first filled cell is bold and starts with `all`, `total` or `sum` (`| | **all ruling-bound rows** | | 190 |`):
                each of its numeric cells is the sum of that column over the data rows above it (since the previous total row, or since the
                header), counted only when every one of those rows has a number there.
  total line    the first line after a table (or the line before its header) that says `total`, `in all` or `altogether` and gives
                `N functions` and/or `M B`: N is the sum of a function-count column (a header that names functions, or a census count
                label `rows` / `match now`; never bytes, the row number `#` or another count such as `tests`), or the data-row count
                when each row names one function; M one of its byte columns' sums (a header with `byte` or `B`). No such column and no
                one-function rows: N is not checked (review m7-retrolint3fix P2: skip, never guess).
  row subset    `rows (5, 7, 8, 9)` / `rows 1-4` followed in the same sentence by `N functions, M B`: a function-count column and the byte column
                right after it (by header, as for the total line) of the nearest table above whose first column is `#` sum to N and M over
                exactly those rows, or, when each row names one function, N is the number of rows named and M a byte column's sum (the m7-bytepair1 r1 review: the
                style/layout rollups beside docs/ruling-candidates.md's table no longer summed from its rows).
  section count (reports only, `summary=True`) a summary line `N <words>` whose words begin with a `##`/`###` heading's first words
                (`19 of them were byte-identical as written` and `### Byte-identical as written`): N is the number of distinct functions
                that section's table (first column) or list (each item's head, up to its first `:`) names (the m7-retry33a r1 review:
                the summary said 20 / 11 / 10, its tables 19 / 12 / 9).

  .venv/bin/python tools/tablesum.py FILE...      one line per finding `FILE:LINE: what`; exit 0 clean, 1 findings, 2 usage

Library: `check(text, summary=False)` -> [(line, message)]; tools/reportlint.py runs it as rule [N1] over the report and the docs its range
changes. Tests: tests/test_tablesum.py.
"""
import re
import sys
from pathlib import Path

NUM_RE = re.compile(r"^~?(\d{1,3}(?:,\d{3})+|\d+)(?:\s*B)?$")
TOTAL_LABEL = re.compile(r"^\*\*\s*(?:all\b|total|sum\b)", re.I)
_TW = r"(?:in\s+total|total(?:ling|s)?|in\s+all|altogether)"
_N = r"(\d{1,3}(?:,\d{3})+|\d+)"
TOTAL_WORDS = re.compile(r"\b" + _TW + r"\b", re.I)
# the count beside its total word: `N functions in total`, `in all N functions`, `total: N functions (M B)`
FUNCS_RE = re.compile(r"\b" + _TW + r"\W{0,3}" + _N + r"\s+functions?\b|\b" + _N + r"\s+functions?\s+" + _TW + r"\b", re.I)
BYTES_RE = re.compile(r"\b" + _TW + r"\W{0,3}(?:\d[\d,]*\s+functions?\W{0,3}\s*)?" + _N + r"\s*B\b|\b" + _N + r"\s*B\)?\s+" + _TW + r"\b", re.I)
SUBSET_RE = re.compile(r"\b[Rr]ows?\s+\(?((?:[A-Z]?\d+\s*(?:[-–]\s*[A-Z]?\d+)?\s*(?:,|and)?\s*)+)\)?")
PAIR_RE = re.compile(r"(\d{1,3}(?:,\d{3})+|\d+)\s+functions?\W{0,4}\s*(\d{1,3}(?:,\d{3})+|\d+)\s*B\b")
OTHER_UNIT = re.compile(r"\b(?:rows?|tries|try|attempts?|lines?|files?|tests?|commits?|questions?|jobs?|cases?|runs?|sites?|bytes?|B)\b")
ENUM_BEFORE = re.compile(r"\b(?:items?|tasks?|steps?|rows?|phases?|questions?|Q|#|r|round|attempt|addendum|finding)\s*(?:\d+\s*(?:\([^)]*\))?\s*(?:,|and|to|-)\s*)*$", re.I)
FUNC_NAME = re.compile(r"`([A-Za-z_]\w*)`")
NOT_FUNC = re.compile(r"^(?:D|jtbl|L|B|g)_|^[A-Z_0-9]+$|\.")


def _int(s):
    return int(s.replace(",", ""))


def num(cell):
    c = cell.strip().strip("*").strip().replace("`", "")
    m = NUM_RE.match(c)
    return _int(m.group(1)) if m else None


def cells(line):
    s = line.strip()
    return [c.strip() for c in s.strip("|").split("|")] if s.startswith("|") else None


def tables(lines):
    """[(header line index, header cells, [(line index, cells)])] of the markdown tables (0-based indices)."""
    out, i = [], 0
    while i + 1 < len(lines):
        h, sep = cells(lines[i]), lines[i + 1].strip()
        if h and re.fullmatch(r"\|?\s*:?-{2,}:?\s*(?:\|\s*:?-{2,}:?\s*)*\|?", sep):
            rows, j = [], i + 2
            while j < len(lines) and cells(lines[j]) is not None:
                rows.append((j, cells(lines[j])))
                j += 1
            out.append((i, h, rows))
            i = j
        else:
            i += 1
    return out


def is_total(row):
    first = next((c for c in row if c), "")
    return bool(TOTAL_LABEL.match(first))


def col_sums(rows, ncols):
    """{column: sum} over the columns where every row has a number."""
    sums = {}
    for c in range(ncols):
        vals = [num(r[c]) if c < len(r) else None for r in rows]
        if rows and all(v is not None for v in vals):
            sums[c] = sum(vals)
    return sums


def byte_cols(header):
    return {c for c, h in enumerate(header) if re.search(r"\bbytes?\b|\bB\b|\bsize\b", h, re.I)}


ID_COL = re.compile(r"^(?:#|no\.?|nr\.?|id|rank|item|step|round|try|attempt|line)$", re.I)
FUNC_COL = re.compile(r"\bfunc(?:tion)?s?\b|\bfns?\b", re.I)
NAME_COL = re.compile(r"\bfunc(?:tion)?\b|\bname\b|\bsymbol\b", re.I)


# the census tables' function-count labels (docs/ruling-candidates.md: `rows` = the functions of a form, `match now` = those matching today)
CENSUS_COUNT = re.compile(r"^(?:rows|match now)$", re.I)


def count_cols(header, sums):
    """The numeric columns a function total may be read against: only a column whose header names functions (`functions`, `fns`) or is a
    census count label (`rows`, `match now`); never a byte column or the row-number column (`#`, `id`, ...). Any other numeric column
    (`tests`, `tries`, ...) counts something else: no check against it (review m7-retrolint3fix P2: skip, never guess)."""
    return [c for c in sums if c < len(header) and c not in byte_cols(header) and not ID_COL.match(header[c].strip().strip("*`"))
            and (FUNC_COL.search(header[c]) or CENSUS_COUNT.match(header[c].strip().strip("*`")))]


def rows_are_functions(header, rows, sums):
    """True when each data row stands for one function, so the row count is a function count: no column counts functions, and a column
    that is no number names one function per row (a header `function` / `name`, or a function name in every row)."""
    if any(FUNC_COL.search(header[c]) for c in sums if c < len(header)):
        return False
    for c in range(len(header)):
        if c in sums:
            continue
        if NAME_COL.search(header[c]):
            return True
        heads = [r[c] if c < len(r) else "" for r in rows]
        if heads and all(any(not NOT_FUNC.search(n) and "_" in n for n in FUNC_NAME.findall(h)) for h in heads):
            return True
    return False


def _total_rows(start, header, rows):
    out, seg, every = [], [], []
    for ln, r in rows:
        if not is_total(r):
            seg.append(r)
            every.append(r)
            continue
        for c in range(len(r)):
            t = num(r[c])
            if t is None or c == 0 and not header[0].strip():
                continue
            twins = [d for d in range(len(header)) if header[d].strip().lower() == (header[c].strip().lower() if c < len(header) else None)]
            cands = []
            for part in (seg, every):
                sums = col_sums(part, len(header))
                cands += [x for x in (sums.get(c), sum(sums[d] for d in twins) if twins and all(d in sums for d in twins) else None) if x is not None]
            if cands and t not in cands:
                out.append((ln + 1, f"the total row says {t:,} under `{header[c] if c < len(header) else c}`; the {len(seg)} row(s) above it sum to {cands[0]:,}"))
        seg = []
    return out


def _total_line(lines, start, header, rows, end):
    out = []
    data = [r for _, r in rows if not is_total(r)]
    sums = col_sums(data, len(header))
    bsums = {v for c, v in sums.items() if c in byte_cols(header)}
    for k in (end, start - 1):
        while 0 <= k < len(lines) and not lines[k].strip() and k != start - 1:
            k += 1                                   # the first non-empty line after the table
        if not (0 <= k < len(lines)) or not TOTAL_WORDS.search(lines[k]) or lines[k].lstrip().startswith(("|", "#")):
            continue
        f, b = FUNCS_RE.search(lines[k]), BYTES_RE.search(lines[k])
        fv = f and (f.group(1) or f.group(2))
        bv = b and (b.group(1) or b.group(2))
        # only a function-count column, or the row count when each row is one function (review m7-retrolint3 P2: never `#` or bytes)
        fsums = {sums[c] for c in count_cols(header, sums)}
        rowsf = rows_are_functions(header, data, sums)
        if f and (fsums or rowsf) and _int(fv) not in fsums | ({len(data)} if rowsf else set()):
            out.append((k + 1, f"says {fv} functions in total next to the table at line {start + 1}; "
                        + (f"it has {len(data)} rows, one function each" if rowsf else f"its function column sums to {', '.join(f'{v:,}' for v in sorted(fsums))}")))
        if b and bsums and _int(bv) not in bsums:
            out.append((k + 1, f"says {bv} B in total next to the table at line {start + 1}; its byte column sums to {', '.join(f'{v:,}' for v in sorted(bsums))}"))
    return out


def _ids(text):
    out = []
    for part in re.split(r"\s*(?:,|\band\b)\s*", text.strip()):
        m = re.fullmatch(r"([A-Z]?)(\d+)\s*[-–]\s*\1(\d+)", part.strip())
        if m:
            out += [f"{m.group(1)}{n}" for n in range(int(m.group(2)), int(m.group(3)) + 1)]
        elif re.fullmatch(r"[A-Z]?\d+", part.strip()):
            out.append(part.strip())
    return out


def _subsets(lines, tabs):
    out = []
    keyed = [(s, h, rows) for s, h, rows in tabs if h and h[0].strip() == "#"]
    for k, line in enumerate(lines):
        if line.lstrip().startswith("|"):
            continue
        for m in SUBSET_RE.finditer(line):
            tail = line[m.end():]
            stop = re.search(r"(?<=[a-z0-9)*])\.\s", tail)
            p = PAIR_RE.search(tail[:stop.start()] if stop else tail)
            above = [t for t in keyed if t[0] < k]
            ids = _ids(m.group(1))
            if not p or not above or len(ids) < 2:
                continue
            s, h, rows = above[-1]
            byid = {r[0].strip().strip("*"): r for _, r in rows}
            if not all(i in byid for i in ids):
                continue
            sums = col_sums([byid[i] for i in ids], len(h))
            n, b = _int(p.group(1)), _int(p.group(2))
            # a function-count column beside a byte column, by header (review m7-retrolint3 P2: never `#`, never two count columns), or
            # the selected row count and a byte column when each row names one function (review m7-retrolint3fix P2); else no check
            pairc = [c for c in count_cols(h, sums) if c + 1 in sums and c + 1 in byte_cols(h)]
            pairs = [(sums[c], sums[c + 1]) for c in pairc]
            if not pairc and rows_are_functions(h, [byid[i] for i in ids], sums):
                pairs = [(len(ids), sums[c]) for c in sorted(sums) if c in byte_cols(h)]
            if pairs and (n, b) not in pairs:
                out.append((k + 1, f"rows {', '.join(ids)} of the table at line {s + 1} are said to be {n:,} functions, {b:,} B; "
                            f"their adjacent columns sum to {', '.join(f'{x:,} / {y:,} B' for x, y in pairs)}"
                            + (" (one function per row)" if not pairc else "")))
    return out


def _section_names(lines, a, b):
    """The distinct function names a function inventory names: a section whose every table row (first column) or every list item (its head,
    up to the first `:`) names a function; None for any other section (prose, check lists, mixed lists)."""
    heads = [r[0] for _, _, rows in tables(lines[a:b]) for _, r in rows if not is_total(r)]
    heads += [x.split(":", 1)[0] if re.search(r"`\s*:", x) else x for x in lines[a:b] if re.match(r"\s*(?:[-*]|\d+\.)\s", x)]
    found = [{n for n in FUNC_NAME.findall(h) if not NOT_FUNC.search(n) and "_" in n} for h in heads]
    if len(heads) < 2 or not all(found):
        return None
    return set().union(*found)


def _sections(lines, summary_rows):
    out = []
    heads = [(k, re.sub(r"\(.*", "", re.sub(r"^#+\s*", "", x)).strip()) for k, x in enumerate(lines) if re.match(r"#{2,3}\s", x)]
    for idx, (k, title) in enumerate(heads):
        words = title.lower().split()
        if not words or words[0] in ("summary", "checks", "commits", "questions", "the", "per", "functions", "function", "tests", "files", "notes") or OTHER_UNIT.fullmatch(words[0]):
            continue                             # a heading that only says what the items are is too common a word to read a count against
        end = heads[idx + 1][0] if idx + 1 < len(heads) else len(lines)
        names = _section_names(lines, k + 1, end)
        if not names:
            continue
        kw = [w.rstrip(",") for w in words[:2]]
        kw[-1] = re.sub(r"(?:es|s)$", "", kw[-1]) if len(kw[-1]) > 3 else kw[-1]
        pat = re.compile(r"\b(\d+)\b((?:(?!\d)[^.;,])*?)\b" + r"\s+".join(re.escape(w) for w in kw), re.I)
        for ln, x in summary_rows:
            for m in pat.finditer(x):
                if len(m.group(2)) > 40 or OTHER_UNIT.search(m.group(2)) or ENUM_BEFORE.search(x[:m.start()]):
                    continue                     # `21 rows with a new form`: N counts something else
                if int(m.group(1)) != len(names):
                    out.append((ln, f"says {m.group(1)} {' '.join(kw)}...; the section `{title}` (line {k + 1}) names {len(names)} functions"))
    return out


def check(text, summary=False, summary_rows=None):
    lines = text.splitlines()
    tabs = tables(lines)
    out = []
    for s, h, rows in tabs:
        end = rows[-1][0] + 1 if rows else s + 2
        out += _total_rows(s, h, rows)
        out += _total_line(lines, s, h, rows, end)
    out += _subsets(lines, tabs)
    if summary and summary_rows:
        out += _sections(lines, summary_rows)
    return sorted(set(out))


def main(argv=None):
    argv = sys.argv[1:] if argv is None else argv
    if not argv or argv[0].startswith("-"):
        print("usage: tablesum.py FILE...", file=sys.stderr)
        return 2
    n = 0
    for f in argv:
        p = Path(f)
        if not p.is_file():
            print(f"tablesum: no such file: {f}", file=sys.stderr)
            return 2
        for ln, msg in check(p.read_text(errors="replace")):
            print(f"{f}:{ln}: {msg}")
            n += 1
    print(f"tablesum: {n} finding{'s' if n != 1 else ''}")
    return 1 if n else 0


if __name__ == "__main__":
    sys.exit(main())
