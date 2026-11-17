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

A claim the log contradicts, a log that is not there, or a pass the log does not reach is a finding. The cases it was made
for: segroute102's review (a doc said one phase-1 hit; the retained log has two, at 9772 and 19336) and segroute100's
(the fight was declared at attack 5; the retained fight log holds buster_attack=3 part0=14). Tests: tests/test_evidence.py.
"""
import re
from pathlib import Path

LINE_RE = re.compile(r"^[\s#>*_`-]*Evidence:[*_`]*\s*`?(?P<path>[^\s`]+\.log)`?(?:\s+passes\s+(?P<a>\d+)\s*(?:-|\.\.)\s*(?P<b>\d+))?\s*:\s*(?P<claims>.*)$")
CLAIM_RE = re.compile(r"^(?P<key>[A-Za-z_][\w]*)(?:@(?P<at>\d+|end))?=(?P<val>-?\w+)$")


def declared(text):
    """[(line number, path, (A, B) or None, [claim tokens])] of the text's evidence lines that declare at least one figure."""
    out = []
    for i, line in enumerate(text.splitlines(), 1):
        m = LINE_RE.match(line)
        if not m:
            continue
        toks = [t.strip("`*.") for t in re.split(r"[\s,;]+", m.group("claims")) if t.strip("`*.")]
        if any(CLAIM_RE.match(t) for t in toks):
            win = (int(m.group("a")), int(m.group("b"))) if m.group("a") else None
            out.append((i, m.group("path"), win, toks))
    return out


def read_log(path):
    """([(pass, {key: value})] of the S lines in pass order, {key: value} of the end line or None)."""
    rows, end = [], None
    with open(path, errors="replace") as f:
        for line in f:
            if line.startswith("S ") or line.startswith("end "):
                d = dict(kv.split("=", 1) for kv in line.split()[1:] if "=" in kv)
                if line.startswith("end "):
                    end = d
                elif d.get("pass", "").isdigit():
                    rows.append((int(d["pass"]), d))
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


def resolve(path, tree):
    p = Path(path).expanduser()
    return p if p.is_absolute() else Path(tree) / p


def check(text, tree, cache=None):
    """-> [(line number, finding text)] for the text's evidence lines, against the logs they name."""
    cache = {} if cache is None else cache
    out = []
    for line, path, win, toks in declared(text):
        full = resolve(path, tree)
        if full not in cache:
            try:
                cache[full] = read_log(full)
            except OSError:
                cache[full] = None
        log = cache[full]
        if log is None:
            out.append((line, f"evidence {path} is not there: keep the cited log (or name it by an absolute path in the tree that holds it)"))
            continue
        rows, end = log
        sel = [r for r in rows if not win or win[0] <= r[0] <= win[1]]
        if not sel:
            out.append((line, f"evidence {path} has no sample" + (f" in passes {win[0]}-{win[1]}" if win else "")))
            continue
        hits, heals = hp_changes(rows, win)
        for t in toks:
            m = CLAIM_RE.match(t)
            if not m:
                continue
            key, at, val = m.group("key"), m.group("at"), m.group("val")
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
