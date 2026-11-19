#!/usr/bin/env python3
"""Evidence lines: route figures declared beside the retained probe log they come from, checked against that log.

Used by tools/reportlint.py and tools/routelint.py (rule [V1]); no command line of its own. A text (a report, a doc, a press
header, a manifest `evidence` field) declares figures in one explicit line, never in prose (prose is not read):

  Evidence: PATH [passes A-B]: CLAIM CLAIM ...

PATH is a probe log (`build/pc/.../probe.log`, written by the jev replay: one `S pass=N key=value ...` line per sampled pass and
an `end pass=N ...` line); absolute, `~/...`, or relative to the tree. `passes A-B` limits the claims to those passes (default:
the whole log). Claims are separated by spaces, commas or semicolons:

  KEY=V        every sampled pass in the window has KEY=V (a loadout: `buster_attack=3 part0=14`)
  KEY@P=V      the last sample at or before pass P has KEY=V (`hp@19336=16`); `KEY@end=V` reads the `end` line
  hits=N       N drops of `hp` in the window (a drop to 0 with `hp_max` 0 is a load, not a hit)
  heals=N      N rises of `hp` from a live value (above 0) in the window

A claim the log contradicts, a log that is not there, or a pass the log does not reach is a finding. Fail closed on what cannot
be read (m7-retrolint4fix2 review, finding 5): an explicit `Evidence:` line with a token outside this grammar (`hp@END=80`, a word
of prose outside parentheses: `(...)` is a comment), or with no claim at all, is a finding naming the token; an `S` sample whose `pass` is missing or not a number, or an
`end` line whose `pass` is not a number, makes the log unreadable (a finding naming the log and line), never a silently dropped row. A header
that starts the grammar (`Evidence:` and a `.log` path) and does not parse is a malformed header (a finding naming what is wrong:
`passes 10–20` with an en dash, no `:` before the claims), never skipped (m7-retrolint4fix3 review, finding 3); `Evidence:` before
a folder, a card or prose, or a log named with only a `(...)` remark, is not a log claim and is not read.

Window coverage (checked before any claim, retrolint2 review P2): the log covers passes FIRST..LAST, FIRST its first `S` sample and
LAST the later of its last sample and its `end` line. Sampling-boundary policy: the log's step is the smallest gap between two
consecutive samples (2 in the jev replay's logs), and a declared window may overhang the covered span by less than one step at
either side (a boundary that falls between two samples is still observed); a window that starts a step or more before FIRST, or
ends a step or more after LAST, is a finding naming the uncovered prefix or suffix (`passes A-B`), and its `hits=`/`heals=` counts
and unqualified `KEY=V` claims are not checked (the log cannot support them). `KEY@P=V` and `KEY@end=V` claims are checked as usual. The cases it was made
for: segroute102's review (a doc said one phase-1 hit; the retained log has two, at 9772 and 19336) and segroute100's
(the fight was declared at attack 5; the retained fight log holds buster_attack=3 part0=14). Tests: tests/test_evidence.py.
"""
import re
from pathlib import Path

LINE_RE = re.compile(r"^[\s#>*_`-]*Evidence:[*_`]*\s*`?(?P<path>[^\s`]+\.log)`?(?:\s+passes\s+(?P<a>\d+)\s*(?:-|\.\.)\s*(?P<b>\d+))?\s*:\s*(?P<claims>.*)$")
# An explicit evidence header: `Evidence:` and a `.log` path, the start of the grammar. A line that starts so and fails LINE_RE is a
# malformed header (a finding), never skipped (m7-retrolint4fix3 review, finding 3: `passes 10–20` with an en dash, a missing `:`).
# `Evidence:` before a folder, a card or prose (`Evidence: build/pc/x/ (local)`) is not a log claim and stays unread.
HEAD_RE = re.compile(r"^[\s#>*_`-]*Evidence:[*_`]*\s*`?(?P<path>[^\s`]+\.log)(?![\w.])")
CLAIM_RE = re.compile(r"^(?P<key>[A-Za-z_][\w]*)(?:@(?P<at>\d+|end))?=(?P<val>-?\w+)$")


def malformed(text):
    """[(line number, finding text)] of the text's evidence headers (HEAD_RE) that LINE_RE does not read, naming what is wrong."""
    out = []
    for i, line in enumerate(text.splitlines(), 1):
        h = HEAD_RE.match(line)
        if not h or LINE_RE.match(line):
            continue
        rest = line[h.end():].lstrip("` ")
        if not re.sub(r"\([^()]*\)|[\s.,;*_`]", "", rest):
            continue                                        # a log named with only a `(...)` remark: a pointer, no figure
        if re.match(r"passes\b", rest) and not re.match(r"passes\s+\d+\s*(?:-|\.\.)\s*\d+\s*:", rest):
            why = "its window is not `passes A-B` or `passes A..B` (digits, an ASCII hyphen or `..`) followed by `:`"
        elif ":" not in rest:
            why = "no `:` separates the log from its claims"
        else:
            why = "only `passes A-B` may stand between the log and the `:` before its claims"
        out.append((i, f"evidence {h.group('path')}: malformed header ({why}): write `Evidence: PATH [passes A-B]: CLAIM ...`, "
                       "or drop `Evidence:` if the line is prose"))
    return out


def declared(text):
    """[(line number, path, (A, B) or None, [claim tokens])] of the text's explicit evidence lines (malformed tokens kept: check()
    reports them)."""
    out = []
    for i, line in enumerate(text.splitlines(), 1):
        m = LINE_RE.match(line)
        if not m:
            continue
        claims = re.sub(r"\([^()]*\)", " ", m.group("claims"))      # a parenthesised remark is a comment, not a claim
        toks = [t.strip("`*.") for t in re.split(r"[\s,;]+", claims) if t.strip("`*.")]
        win = (int(m.group("a")), int(m.group("b"))) if m.group("a") else None
        out.append((i, m.group("path"), win, toks))
    return out


class MalformedLog(ValueError):
    """A state line the log cannot be read by: the log gives no evidence."""


def read_log(path):
    """([(pass, {key: value})] of the S lines in pass order, {key: value} of the end line or None). An `S` line without a numeric
    pass, or an `end` line with a non-numeric one, raises MalformedLog naming the line."""
    rows, end = [], None
    with open(path, "rb") as f:
        for n, raw in enumerate(f, 1):
            if raw.startswith(b"S ") or raw.startswith(b"end "):
                line = raw.decode("utf-8")              # strict: a state line that does not decode is an error, never a guess
                d = dict(kv.split("=", 1) for kv in line.split()[1:] if "=" in kv)
                if line.startswith("end "):
                    if "pass" in d and not d["pass"].isdigit():
                        raise MalformedLog(f"{path}:{n}: the end line's pass is not a number (pass={d['pass']})")
                    end = d
                elif d.get("pass", "").isdigit():
                    rows.append((int(d["pass"]), d))
                else:
                    raise MalformedLog(f"{path}:{n}: an `S` sample with no numeric pass ({line.strip()[:60]})")
    rows.sort(key=lambda r: r[0])
    return rows, end


def _int(v):
    try:
        return int(v, 0)
    except (TypeError, ValueError):
        return None


def hp_changes(rows, win):
    """(hits, heals) in the window: hp drops (not a load to 0 with hp_max 0) and rises from a live value."""
    hits = heals = 0
    for (_, a), (p, b) in zip(rows, rows[1:]):
        if win and not win[0] <= p <= win[1]:
            continue
        x, y = _int(a.get("hp")), _int(b.get("hp"))
        if x is None or y is None or x == y:
            continue
        if y < x and not (y == 0 and _int(b.get("hp_max")) == 0):
            hits += 1
        elif y > x and x > 0:
            heals += 1
    return hits, heals


def coverage(rows, end):
    """(FIRST, LAST, step) of the log: its first sample, the later of its last sample and its end line, the smallest sample gap."""
    first, last = rows[0][0], rows[-1][0]
    endp = _int((end or {}).get("pass"))
    if endp is not None:
        last = max(last, endp)
    steps = [b[0] - a[0] for a, b in zip(rows, rows[1:]) if b[0] > a[0]]
    return first, last, min(steps) if steps else 1


def uncovered(rows, end, win):
    """[(A, B)] of the declared window's passes the log does not cover (a prefix, a suffix), under the one-step boundary policy."""
    if not win or not rows:
        return []
    first, last, step = coverage(rows, end)
    out = []
    if win[0] <= first - step:
        out.append((win[0], min(first - 1, win[1])))
    if win[1] >= last + step:
        out.append((max(last + 1, win[0]), win[1]))
    return out


def resolve(path, tree):
    p = Path(path).expanduser()
    return p if p.is_absolute() else Path(tree) / p


def check(text, tree, cache=None):
    """-> [(line number, finding text)] for the text's evidence lines, against the logs they name."""
    cache = {} if cache is None else cache
    out = malformed(text)
    for line, path, win, toks in declared(text):
        bad = [t for t in toks if not CLAIM_RE.match(t)]
        for t in bad:
            out.append((line, f"evidence {path}: `{t}` is not a claim (KEY=V, KEY@P=V, KEY@end=V, hits=N, heals=N): "
                              "write it in the grammar, or leave figures out of the Evidence line"))
        if not toks:
            out.append((line, f"evidence {path} declares no claim: give one (KEY=V, ...) or drop the line"))
        if len(bad) == len(toks):
            continue                                        # nothing left to check against the log
        full = resolve(path, tree)
        if full not in cache:
            try:
                cache[full] = read_log(full)
            except OSError:
                cache[full] = None
            except UnicodeDecodeError as e:
                cache[full] = f"evidence {path} has a state line that is not UTF-8 ({e.reason} at byte {e.start}): its claims cannot be checked"
            except MalformedLog as e:
                cache[full] = f"evidence {path} is malformed ({e}): its claims cannot be checked"
        log = cache[full]
        if log is None:
            out.append((line, f"evidence {path} is not there: keep the cited log (or name it by an absolute path in the tree that holds it)"))
            continue
        if isinstance(log, str):
            out.append((line, log))
            continue
        rows, end = log
        gaps = uncovered(rows, end, win)                   # coverage first: never a silent intersection of window and samples
        first, last, _ = coverage(rows, end) if rows else (None, None, None)
        for a, b in gaps:
            out.append((line, f"evidence {path} does not cover passes {a}-{b} of the declared window {win[0]}-{win[1]} "
                              f"(it covers {first}-{last}): narrow the window or keep a log that reaches it"))
        sel = [r for r in rows if not win or win[0] <= r[0] <= win[1]]
        if not sel:
            if not gaps:
                out.append((line, f"evidence {path} has no sample" + (f" in passes {win[0]}-{win[1]}" if win else "")))
            continue
        hits, heals = hp_changes(rows, win)
        for t in toks:
            m = CLAIM_RE.match(t)
            if not m:
                continue
            key, at, val = m.group("key"), m.group("at"), m.group("val")
            if gaps and not at:
                continue                                    # a window claim the log cannot support: the coverage finding stands for it
            if key in ("hits", "heals") and not at:
                got = hits if key == "hits" else heals
                if _int(val) != got:
                    out.append((line, f"`{t}`: {path} has {got} {key}" + (f" in passes {win[0]}-{win[1]}" if win else "")))
            elif at == "end":
                have = (end or {}).get(key)
                if have is None:
                    out.append((line, f"`{t}`: {path} has no end line with {key}"))
                elif have != val and _int(have) != _int(val):
                    out.append((line, f"`{t}`: {path} ends with {key}={have}"))
            elif at:
                before = [d for p, d in rows if p <= int(at)]
                if not before or (rows and int(at) > rows[-1][0] + 2):
                    out.append((line, f"`{t}`: {path} has no sample at pass {at} (it covers {rows[0][0]}-{rows[-1][0]})"))
                    continue
                have = before[-1].get(key)
                if have is None:
                    out.append((line, f"`{t}`: {path} records no {key}"))
                elif have != val and _int(have) != _int(val):
                    out.append((line, f"`{t}`: {path} has {key}={have} at pass {at}"))
            else:
                seen = sorted({d.get(key) for _, d in sel} - {None})
                if not seen:
                    out.append((line, f"`{t}`: {path} records no {key}"))
                elif any(v != val and _int(v) != _int(val) for v in seen):
                    out.append((line, f"`{t}`: {path} has {key}={'/'.join(seen[:4])}" + (f" in passes {win[0]}-{win[1]}" if win else "")))
    return out
