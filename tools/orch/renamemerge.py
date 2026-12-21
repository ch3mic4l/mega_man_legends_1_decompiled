"""Rename-aware three-way merge of one conflicted file (m7-renamemerge1), the last resolver step of tools/orch/mergetip.sh.

Naming lanes rename symbols at the same time; a file both sides touched then conflicts only because each side's text still has the
other side's old names. Each side's rename map comes from config/symbols.us.*.txt (merge base vs that side: an entry new or changed at
an address renames that address's base name, or its default func_/D_ name). The other side's map is applied to each side's text, both
maps to the base, and `git merge-file` merges the three normalised texts.

Names are matched per unit: main names unprefixed (an identifier not after a word character or ':') or after `main:`; overlay names
only prefixed (`st1d:old`, `st1d_old`), or bare and quoted inside a per-unit list `("st1a", ["old", ...])` (m7-renamemerge2: the
`tools/pc/configure_pc.py` lists; only that unit's map applies there, main's does not; m7-renamemerge2fix: only a complete
string element, quotes and escapes parsed, so a quoted fragment inside a longer string is left alone; m7-renamemerge2fix2: a list
body must be comma-delimited string literals with whitespace and comments between, else the file is refused;
m7-renamemerge2fix3: every list body, `main`'s and a unit's without a symbols file too, is read and checked before any other
substitution, and inside one only a complete element of that unit's map is renamed). The `.psyq` symbol
files are not read.

Token pass (m7-renamemerge2): a hunk the normalised merge still conflicts on is merged line by line when its two sides have the
same line count, each line pair the same token count, and every differing token pair is a default name (`func_/D_/jtbl_XXXXXXXX`)
against a real name that a symbols file of the base or either side gives that same address (prose names a bare overlay
function the map pass cannot see); the real name is kept. Any other difference leaves the conflict. The pair is looked up in
its own unit (m7-renamemerge2fix: overlay addresses overlap): an explicit `unit:` / `unit_` qualifier first (m7-renamemerge2fix2:
it wins over the enclosing list's unit), else the per-unit list holding it (any list, a unit without a symbols file kept, so its
pairs are refused), else bare: only when exactly one unit has that name at that address and no other unit names the address or
holds the name elsewhere. Inside a list only a complete string element is a pair (the token itself, `unit:token` or
`unit_rest`); any other differing token there is refused.

Several merge bases (criss-cross; m7-renamemerge2): the file is resolved against each real base (its text at that commit, the
maps from that base), and accepted only when every base gives the same clean result; BASEFILE is then not read.

`--symbols FILE...` (m7-renamemerge2): after a symbols file was resolved by a union, drop exact duplicate entry lines (the two
sides held one row at different places: t202, 85 duplicates splat refused) in place; refused (file unchanged) when a name or an
address is left on two different lines.

Refused (exit 1, the reason on stdout; mergetip.sh leaves the conflict open):
- a path another resolver owns (claims, naming history rows, symbols, registries, release lists, the playthrough hub);
- several merge bases whose resolutions differ, or one of which refuses (the reason names the base and the file);
- the two maps rename one old name to different new names, or two old names to one new name (always, whether or not the file
  holds them: m7-renamemerge1fix);
- a new name of one side occurs in the other side's text (or the base's) and names another address there (the other side's or the
  base's symbols have it at another address; m7-renamemerge2fix: a bare element of that unit's per-unit list counts);
- a per-unit list with an unterminated string or no closing `]`, or with syntax other than comma-delimited string literals
  (adjacent literals `"a" "b"`, a prefixed or triple-quoted string, a bare name, a nested list: m7-renamemerge2fix2);
- a normalised text changed anything other than whole map renames (sanity: identifier by identifier, line by line);
- the normalised merge still conflicts.

usage: renamemerge.py --ours REV --theirs REV --path PATH BASEFILE OURSFILE THEIRSFILE OUTFILE
       renamemerge.py --symbols FILE...
exit 0: OUTFILE holds the merged text (or the symbols files are deduplicated); 1: refused; 2: usage or a git failure."""
import argparse
import os
import re
import subprocess
import sys
import tempfile

ENT = re.compile(r"^\s*([A-Za-z_]\w*)\s*=\s*(0x[0-9A-Fa-f]+)\s*;(.*)$")
SYMFILE = re.compile(r"^config/symbols\.us\.(?:ovl\.)?([A-Za-z0-9_]+|main\.extern)\.txt$")
# files the earlier mergetip.sh resolvers own (union rows, registries, symbol merges, release lists, the playthrough hub)
OWNED = re.compile(r"^(docs/claims\.md|docs/naming-log\.md|docs/naming\.md|docs/naming(?:-log)?/[^/]+\.md|config/symbols\..*|src/pc/functest/(functest\.h|main\.c|wraps\.c)"
                   r"|config/release_milestones\.yaml|docs/commands(?:/release)?\.md|tests/test_release_check\.py|docs/pc-playthrough\.md)$")


class Refused(Exception):
    pass


def git(*a, ok=False):
    r = subprocess.run(["git", *a], capture_output=True, text=True)
    if r.returncode:
        if ok:
            return None
        print(f"renamemerge: git {' '.join(a)} failed: {r.stderr.strip()}")
        sys.exit(2)
    return r.stdout


def syms(rev, path):
    """{address: name, ...}, {address: is a function} of one symbols file at REV (empty when the file is absent)."""
    names, isfn = {}, {}
    for line in (git("show", f"{rev}:{path}", ok=True) or "").splitlines():
        m = ENT.match(line)
        if m:
            a = int(m.group(2), 16)
            names[a], isfn[a] = m.group(1), "type:func" in m.group(3)
    return names, isfn


def tables(mb, rev):
    """{unit: (base names, side names, side rename map {old: (new, address)})} for every unit's symbols file at MB or REV."""
    files = set()
    for r in (mb, rev):
        files |= {f for f in git("ls-tree", "-r", "--name-only", r, "config/").split() if SYMFILE.match(f)}
    out = {}
    for f in sorted(files):
        unit = SYMFILE.match(f).group(1)
        (bn, bf), (sn, sf) = syms(mb, f), syms(rev, f)
        mp = {}
        for a, n in sn.items():
            old = bn.get(a) or ("func_%08X" if sf[a] else "D_%08X") % a
            if old != n:
                mp[old] = (n, a)
        out[unit] = (bn, sn, mp)
    return out


def pattern(unit, names):
    alt = "|".join(sorted(map(re.escape, names), key=len, reverse=True))
    if unit == "main":
        return re.compile(rf"(?:(?<![\w:])|(?<=(?<![\w:])main:))({alt})\b")
    return re.compile(rf"(?<=(?<![\w:]){re.escape(unit)}[:_])({alt})\b")


# m7-checkhard4 #4: Python allows `#` comments and newlines anywhere inside the tuple's parentheses, so whitespace and comments may
# stand before the unit's string, before the comma and between the comma and the list's `[`
_GAP = r"(?:\s|#[^\n]*)*"
LIST = re.compile(r"""\(""" + _GAP + r"""(["'])(\w+)\1""" + _GAP + "," + _GAP + r"\[")
# one complete string literal (m7-renamemerge2fix: quotes and backslash escapes, so a quoted fragment inside a longer string is
# not an element); group 2 is its content
STRING = re.compile(r"""(["'])((?:\\.|(?!\1)[^\\\n])*)\1""")
WORD = re.compile(r"\w+")


def list_end(text, at):
    """The offset of the `]` closing the per-unit list body that starts at AT (string literals and `#` comments skipped), or
    Refused when a string is unterminated or the list is not closed."""
    while at < len(text):
        c = text[at]
        if c == "]":
            return at
        if c in "\"'":
            m = STRING.match(text, at)
            if not m:
                raise Refused(f"an unterminated string in a per-unit list at offset {at}")
            at = m.end()
        elif c == "#":
            nl = text.find("\n", at)
            at = len(text) if nl < 0 else nl
        else:
            at += 1
    raise Refused("a per-unit list is not closed")


def list_spans(text, units=None):
    """[(start, end, unit)] of the bodies of per-unit lists `("unit", [...])` whose unit is an overlay in UNITS (None: every
    list, main and units without a symbols file included, for the token pass: m7-renamemerge2fix2)."""
    out = []
    for m in LIST.finditer(text):
        if units is None or (m.group(2) in units and m.group(2) != "main"):
            out.append((m.end(), list_end(text, m.end()), m.group(2)))
    return out


def all_elements(text, a, b):
    """[(start, end)] of the contents of every string element in the list body TEXT[A:B]. The body must be string literals,
    each a whole comma-delimited element, with whitespace and `#` comments between them; anything else (adjacent literals
    `"a" "b"`, a prefixed or triple-quoted string, a name, a call, a nested list) is Refused (m7-renamemerge2fix2)."""
    out, at, want = [], a, "element"  # want: what may come next ("element" also allows the end: a trailing comma or [])
    while at < b:
        c = text[at]
        if c.isspace():
            at += 1
        elif c == "#":
            nl = text.find("\n", at, b)
            at = b if nl < 0 else nl
        elif c in "\"'" and want == "element":
            m = STRING.match(text, at, b)
            if not m:
                raise Refused(f"an unterminated string in a per-unit list at offset {at}")
            out.append((m.start(2), m.end(2)))
            at, want = m.end(), "comma"
        elif c == "," and want == "comma":
            at, want = at + 1, "element"
        else:
            raise Refused(f"per-unit list syntax the resolver cannot read at offset {at} ({c!r})")
    return out


def elements(text, a, b):
    """[(start, end)] of the contents of the string elements in TEXT[A:B] that are one whole identifier (m7-renamemerge2fix)."""
    return [(s, e) for s, e in all_elements(text, a, b) if WORD.fullmatch(text[s:e])]


def apply_plain(text, maps):
    for unit, mp in maps.items():
        if mp:
            text = pattern(unit, mp).sub(lambda m: mp[m.group(1)], text)
    return text


def list_bodies(text):
    """[(start, end, unit, elements)] of every per-unit list body in TEXT (main and units without a symbols file included:
    m7-renamemerge2fix3), each validated by all_elements() before any substitution; overlapping bodies are Refused."""
    out, end = [], -1
    for a, b, unit in list_spans(text):
        if a <= end:
            raise Refused(f"overlapping per-unit lists at offset {a}")
        out.append((a, b, unit, all_elements(text, a, b)))
        end = b
    return out


def apply(text, maps):
    """TEXT with MAPS applied: the name forms outside per-unit lists; inside one (any unit, main and tableless ones included:
    m7-renamemerge2fix3) only a complete string element that is a key of that unit's map (a unit without a map keeps its list)."""
    out, at = [], 0
    for a, b, unit, elems in list_bodies(text):
        mp, body, pos = maps.get(unit, {}), [], a
        for s, e in elems:
            if text[s:e] in mp:
                body += [text[pos:s], mp[text[s:e]]]
                pos = e
        out += [apply_plain(text[at:a], maps), "".join(body), text[pos:b]]
        at = b
    return "".join(out) + apply_plain(text[at:], maps)


def occurs(text, unit, name):
    """True when TEXT names UNIT's NAME: in the unit's name forms, or (an overlay) as a whole element of one of its per-unit
    lists (m7-renamemerge2fix)."""
    if pattern(unit, [name]).search(text):
        return True
    return any(text[s:e] == name for a, b, _u in list_spans(text, {unit}) for s, e in elements(text, a, b))


def token_ok(prev, t, t2, maps):
    """One identifier T became T2: allowed only as one map rename in its unit's form (PREV: the two tokens before T)."""
    if t2 == maps.get("main", {}).get(t) and (prev[-1] != ":" or prev == ["main", ":"]):
        return True
    for unit, mp in maps.items():
        if unit == "main":
            continue
        if t.startswith(unit + "_") and t2 == unit + "_" + mp.get(t[len(unit) + 1:], "\0"):
            return True
        if prev[-2:] == [unit, ":"] and t2 == mp.get(t):
            return True
    return False


TOK = re.compile(r"\w+|\W")


def sane(before, after, maps):
    """True when AFTER is BEFORE with whole-identifier map renames only (checked apart from the regex that made it): outside a
    per-unit list in the name forms of token_ok, inside one (every list found in BEFORE, main and tableless ones included:
    m7-renamemerge2fix3) only a complete string element, renamed by the list unit's map."""
    bm, am = list(TOK.finditer(before)), list(TOK.finditer(after))
    if len(bm) != len(am):
        return False
    bodies = list_bodies(before)
    spans = [(a, b, u) for a, b, u, _e in bodies]
    whole = {se for _a, _b, _u, elems in bodies for se in elems}
    bt = [m.group() for m in bm]
    for i, (x, y) in enumerate(zip(bt, (m.group() for m in am))):
        if x == y:
            continue
        if x == "\n" or y == "\n":
            return False
        unit = next((u for a, b, u in spans if a <= bm[i].start() < b), None)
        if unit is not None:
            if not ((bm[i].start(), bm[i].end()) in whole and y == maps.get(unit, {}).get(x)):
                return False
        elif not token_ok(([""] * 2 + bt[:i])[-2:], x, y, maps):
            return False
    return True


DEFAULT = re.compile(r"^(?:func|D|jtbl)_([0-9A-Fa-f]{8})$")
MARK = 31  # conflict marker size of the normalised merge (longer than any marker-like line a document holds)


def addresses(*tabs):
    """{unit: {name: {address, ...}}} over the base and side names of the tables() TABS (m7-renamemerge2fix: kept per unit, as
    overlay addresses overlap)."""
    at = {}
    for t in tabs:
        for unit, (bn, sn, _mp) in t.items():
            for names in (bn, sn):
                for a, n in names.items():
                    at.setdefault(unit, {}).setdefault(n, set()).add(a)
    return at


def pair_ok(unit, real, addr, at):
    """True when REAL names ADDR in UNIT (None: a bare pair; then exactly one unit must have it, and no other unit may name
    ADDR otherwise or hold REAL at another address, m7-renamemerge2fix)."""
    if unit is not None:
        return addr in at.get(unit, {}).get(real, ())
    units = [u for u, names in at.items() if addr in names.get(real, ())]
    if len(units) != 1:
        return False
    for u, names in at.items():
        if u != units[0] and (real in names or any(addr in a for a in names.values())):
            return False
    return True


QUAL = re.compile(r"(\w+):(\w+)")


def qualified(a, b, at):
    """(unit, a, b) when the tokens A and B both carry one known unit's `unit_` prefix and one of the rests is a default name."""
    for u in sorted(at, key=len, reverse=True):
        if u != "main" and a.startswith(u + "_") and b.startswith(u + "_"):
            ra, rb = a[len(u) + 1:], b[len(u) + 1:]
            if DEFAULT.match(ra) or DEFAULT.match(rb):
                return u, ra, rb
    return None


def token_line(x, y, at, spans=(), elems=None):
    """The token merge of the two lines X and Y (see the docstring's token pass), or None when they differ otherwise. A pair is
    looked up in its unit (m7-renamemerge2fix2): an explicit `unit:` or `unit_` qualifier first, else the per-unit list holding
    it (SPANS: [(start, end, unit)] relative to X; a unit without a symbols file finds nothing and is refused), else bare
    (pair_ok). Inside a list only a complete string element counts (ELEMS: [(start, end)] of the element contents relative to
    X, else read from SPANS): one that is the token itself, `unit:token` or `unit_rest`; any other pair in a list is refused."""
    tx, ty = TOK.findall(x), TOK.findall(y)
    if len(tx) != len(ty):
        return None
    if elems is None:
        try:
            elems = [se for s, e, _u in spans for se in all_elements(x, s, e)]
        except Refused:
            return None
    out, pos = [], 0
    for i, (a, b) in enumerate(zip(tx, ty)):
        if a != b:
            listed = next((u for s, e, u in spans if s <= pos < e), None)
            unit, pa, pb = None, a, b
            if listed is not None:
                el = next(((s, e) for s, e in elems if s <= pos and pos + len(a) <= e), None)
                if el is None:
                    return None  # not inside a complete string element
                content, q = x[el[0]:el[1]], QUAL.fullmatch(x[el[0]:el[1]])
                if content == a:
                    q2 = qualified(a, b, at)
                    unit, pa, pb = q2 if q2 else (listed, a, b)
                elif q and q.start(2) + el[0] == pos and q.group(2) == a:
                    unit = q.group(1)
                else:
                    return None
            elif i >= 2 and tx[i - 1] == ":" and WORD.fullmatch(tx[i - 2]):
                unit = tx[i - 2]  # `unit:name` (a unit without a symbols file finds nothing: refused)
            else:
                q2 = qualified(a, b, at)
                if q2:
                    unit, pa, pb = q2
            da, db = DEFAULT.match(pa), DEFAULT.match(pb)
            if bool(da) == bool(db):
                return None
            d, real = (da, pb) if da else (db, pa)
            if not pair_ok(unit, real, int(d.group(1), 16), at):
                return None
            a = b if da else a
        out.append(a)
        pos += len(tx[i])
    return "".join(out)


def token_pass(merged, at):
    """MERGED (git merge-file output with MARK-size markers, no base section) with every hunk token-merged, or None. Per-unit
    list spans are taken from the ours view of MERGED (each hunk's ours side), so a list's unit reaches its lines in a hunk."""
    lines = merged.split("\n")
    view, offs, inside = [], {}, None
    pos = 0
    for n, ln in enumerate(lines):
        if ln.startswith("<" * MARK + " "):
            inside = "o"
            continue
        if inside == "o" and ln == "=" * MARK:
            inside = "t"
            continue
        if inside == "t" and ln.startswith(">" * MARK + " "):
            inside = None
            continue
        if inside == "t":
            continue
        offs[n] = pos
        view.append(ln)
        pos += len(ln) + 1
    text = "\n".join(view)
    try:
        spans = list_spans(text)
        elems = [se for s, e, _u in spans for se in all_elements(text, s, e)]
    except Refused:
        return None
    out, i = [], 0
    while i < len(lines):
        if not lines[i].startswith("<" * MARK + " "):
            out.append(lines[i])
            i += 1
            continue
        try:
            j = lines.index("=" * MARK, i + 1)
            k = next(n for n in range(j + 1, len(lines)) if lines[n].startswith(">" * MARK + " "))
        except (ValueError, StopIteration):
            return None
        o, t = lines[i + 1:j], lines[j + 1:k]
        if len(o) != len(t):
            return None
        for n, (x, y) in enumerate(zip(o, t), i + 1):
            p = offs[n]
            rel = [(max(s, p) - p, min(e, p + len(x)) - p, u) for s, e, u in spans if s < p + len(x) and e > p]
            rel_el = [(s - p, e - p) for s, e in elems if p <= s and e <= p + len(x)]
            m = token_line(x, y, at, rel, rel_el)
            if m is None:
                return None
            out.append(m)
        i = k + 1
    return "\n".join(out)


def resolve(path, base, ours, theirs, t_ours, t_theirs):
    """The merged text, or Refused. T_OURS/T_THEIRS: tables() of each side."""
    if OWNED.match(path):
        raise Refused(f"{path} belongs to another resolver")
    # Overlay aliases visible to main must not become global main rename maps:
    # another overlay can define the same address/name. Leave these to a human.
    if any(t.get("main.extern", ({}, {}, {}))[2] for t in (t_ours, t_theirs)):
        raise Refused("main external overlay alias changed; merge its consumers manually")
    m_ours = {u: {o: n for o, (n, _a) in t[2].items()} for u, t in t_ours.items()}
    m_theirs = {u: {o: n for o, (n, _a) in t[2].items()} for u, t in t_theirs.items()}
    both = {}
    for u in set(m_ours) | set(m_theirs):
        mo, mt = m_ours.get(u, {}), m_theirs.get(u, {})
        # incompatible maps are refused whatever the files hold (m7-renamemerge1fix: a clash whose old spelling is gone from
        # this file still leaves two names for one address, or one name for two, in the merged tree)
        for old in set(mo) & set(mt):
            if mo[old] != mt[old]:
                raise Refused(f"{u}:{old} renamed to {mo[old]} on ours and {mt[old]} on theirs")
        both[u] = {**mo, **mt}
        olds = {}
        for old, new in both[u].items():
            olds.setdefault(new, set()).add(old)
        for new, os_ in sorted(olds.items()):
            if len(os_) > 1:
                a, b = sorted(os_)[:2]
                raise Refused(f"{u}:{a} and {u}:{b} both renamed to {new}")
    # a new name of one side that already means another address in the other side's (or the base's) text
    for side, t_side, t_other, other_text in (("ours", t_ours, t_theirs, theirs), ("theirs", t_theirs, t_ours, ours)):
        for u, (_bn, _sn, mp) in t_side.items():
            bn, on, _ = t_other.get(u, ({}, {}, {}))
            at = {}
            for table in (bn, on):
                for a, n in table.items():
                    at.setdefault(n, set()).add(a)
            for old, (new, addr) in mp.items():
                if at.get(new, set()) - {addr} and (occurs(other_text, u, new) or occurs(base, u, new)):
                    raise Refused(f"{side} renames {u}:{old} to {new}, which names 0x{min(at[new] - {addr}):08X} on the other side")
    nb, no, nt = apply(base, both), apply(ours, m_theirs), apply(theirs, m_ours)
    for what, raw, norm, mp in (("base", base, nb, both), ("ours", ours, no, m_theirs), ("theirs", theirs, nt, m_ours)):
        if not sane(raw, norm, mp):
            raise Refused(f"normalising {what} changed more than whole map renames")
    with tempfile.TemporaryDirectory() as d:
        for nm, s in (("o", no), ("b", nb), ("t", nt)):
            with open(os.path.join(d, nm), "w") as fh:
                fh.write(s)
        r = subprocess.run(["git", "merge-file", "-p", f"--marker-size={MARK}", "-L", "ours", "-L", "base", "-L", "theirs",
                            os.path.join(d, "o"), os.path.join(d, "b"), os.path.join(d, "t")], capture_output=True, text=True)
    if r.returncode < 0 or r.returncode > 127:
        raise Refused(f"git merge-file failed: {r.stderr.strip()}")
    if r.returncode:
        out = token_pass(r.stdout, addresses(t_ours, t_theirs))
        if out is None:
            raise Refused(f"{path}: the normalised merge still conflicts")
        return out
    return r.stdout


def resolve_bases(path, mbs, ours_rev, theirs_rev, ours, theirs, base=None):
    """resolve() against each merge base in MBS (BASE: the base text when there is one base); one result, or Refused."""
    if len(mbs) == 1 and base is not None:
        return resolve(path, base, ours, theirs, tables(mbs[0], ours_rev), tables(mbs[0], theirs_rev))
    results = {}
    for mb in mbs:
        text = git("show", f"{mb}:{path}", ok=True)
        if text is None:
            raise Refused(f"{path} is absent in merge base {mb[:10]}")
        try:
            results[mb] = resolve(path, text, ours, theirs, tables(mb, ours_rev), tables(mb, theirs_rev))
        except Refused as e:
            raise Refused(f"merge base {mb[:10]} of {len(mbs)}: {e}")
    if len(set(results.values())) > 1:
        raise Refused(f"{path}: the {len(mbs)} merge bases give different results")
    return next(iter(results.values()))


def symbols_dedup(text):
    """TEXT of a symbols file without exact duplicate entry lines (the first kept), or Refused when a name or an address is
    left on two different lines."""
    seen, names, addrs, out = set(), {}, {}, []
    for line in text.splitlines(True):
        m = ENT.match(line)
        if not m:
            out.append(line)
            continue
        # only the line terminator removed (m7-renamemerge2fix): rows differing in trailing whitespace are not duplicates and
        # reach the name/address check below
        key = (line.splitlines() or [""])[0]
        if key in seen:
            continue
        seen.add(key)
        name, addr = m.group(1), int(m.group(2), 16)
        if name in names:
            raise Refused(f"{name} on two lines ({names[name]!r}, {key!r})")
        if addr in addrs:
            raise Refused(f"0x{addr:08X} named twice ({addrs[addr]!r}, {key!r})")
        names[name] = addrs[addr] = key
        out.append(line)
    return "".join(out)


def main_symbols(paths):
    texts = {}
    try:
        for p in paths:
            with open(p, encoding="utf-8") as fh:
                texts[p] = symbols_dedup(fh.read())
    except Refused as e:
        print(f"renamemerge: refused: {p}: {e}")
        return 1
    except (OSError, UnicodeDecodeError) as e:
        print(f"renamemerge: {e}")
        return 2
    for p, s in texts.items():
        with open(p, encoding="utf-8") as fh:
            n = len(fh.read().splitlines()) - len(s.splitlines())
        with open(p, "w", encoding="utf-8") as fh:
            fh.write(s)
        print(f"renamemerge: {p}: {n} duplicate row(s) dropped")
    return 0


def main(argv=None):
    argv = sys.argv[1:] if argv is None else argv
    if argv[:1] == ["--symbols"]:
        if len(argv) < 2:
            print("usage: renamemerge.py --symbols FILE...")
            return 2
        return main_symbols(argv[1:])
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("--ours", required=True)
    ap.add_argument("--theirs", required=True)
    ap.add_argument("--path", required=True)
    ap.add_argument("files", nargs=4, metavar="FILE")
    a = ap.parse_args(argv)
    try:
        if OWNED.match(a.path):
            raise Refused(f"{a.path} belongs to another resolver")
        mbs = git("merge-base", "--all", a.ours, a.theirs).split()
        if not mbs:
            raise Refused("no merge base")
        try:
            ours, theirs = (open(f, encoding="utf-8").read() for f in a.files[1:3])
            # several bases: the index base (stage 1) is Git's virtual one; each real base's text is read instead
            base = open(a.files[0], encoding="utf-8").read() if len(mbs) == 1 else None
            out = resolve_bases(a.path, mbs, a.ours, a.theirs, ours, theirs, base)
        except UnicodeDecodeError:
            raise Refused(f"{a.path} is not UTF-8 text")
    except Refused as e:
        print(f"renamemerge: refused: {e}")
        return 1
    with open(a.files[3], "w", encoding="utf-8") as fh:
        fh.write(out)
    print(f"renamemerge: {a.path} resolved (both sides' renames applied)")
    return 0


if __name__ == "__main__":
    sys.exit(main())
