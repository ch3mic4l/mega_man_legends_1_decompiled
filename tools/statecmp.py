#!/usr/bin/env python3
"""State comparison: generated summaries of two route captures, for a report to quote instead of hand-counted figures.

  .venv/bin/python tools/statecmp.py state A[@PASS|@end] B[@PASS|@end] [--allow KEY,...] [--drop KEY,...]
  .venv/bin/python tools/statecmp.py checkpoints A B --pass P [--pass P ...] [--allow KEY,...] [--drop KEY,...]
  .venv/bin/python tools/statecmp.py lines A B [--drop KEY,...]

A capture is a jev replay (`.jev`) or a probe log (`probe.log`): one `S pass=N key=value ...` line per sampled pass and an
`end pass=N ...` line (tools/evidence.py reads the same lines). Its replay id is the file name without the extension, with the
run folder in front when it lies in one (`run-lhy7l96_/card-attack`). The record marker (`S`, `end`) is never a field.

  state        One state line from each capture (default `@end`, the end line). `@PASS` must be a sampled pass of that capture:
               a pass the capture does not hold exactly is an error naming the samples on each side (segroute111 review: a trace
               sampled every two passes was cited for passes 87279 and 91353 it does not contain). Prints the field counts
               (key=value tokens, distinct keys, repeated keys: segroute113fix review, 73 tokens and 72 keys counted as "74
               fields"), the shared key set, the keys only one side has (not compared), the equal and the differing fields, and
               the state-identity verdict.
  checkpoints  The same at each `--pass` in both captures: one table row per pass.
  lines        Every pass both captures sampled, compared line by line; A and B are files or folders (folders pair their
               captures by name, a `.jev` before a `.log`, files with no state line skipped: the children of two re-rooted
               cards). One table row per pair: lines on each side, common passes, lines equal raw, lines equal on the shared
               keys, differing lines and the first difference (pass and fields). Keys only one side has are dropped and named,
               so a schema change is not counted as a difference (segroute113fix review: 0 raw matches, the published counts
               came from the shared keys).

State identity (user 2026-11-17, docs/lane-rules.md "Route rules: state identity"): a re-rooted card may differ from the card it
replaces only in life, the save pass and rand_calls: `--allow` defaults to `hp,pass,rand_calls`, and every other shared key must
match. `--drop` removes keys from the comparison (named in the output). The verdict compares shared keys only; keys only one side
has are listed apart so the report can say why.

Exit: 0 (state, checkpoints: every pass sampled and the identity holds; lines: always), 1 (a pass not sampled, or the identity
fails), 2 (usage, a capture missing or holding no state line). Tests: tests/test_statecmp.py.
"""
import argparse
import sys
from pathlib import Path

ALLOW = ("hp", "pass", "rand_calls")
RUN_PREFIXES = ("run-", "farm-")


def parse(line):
    """[(key, value)] of a state line's key=value tokens, in order (repeats kept), or None if it is not one."""
    if not (line.startswith("S ") or line.startswith("end ")):
        return None
    return [tuple(t.split("=", 1)) for t in line.split()[1:] if "=" in t]


class Capture:
    def __init__(self, path):
        self.path = Path(path)
        self.rows, self.end = {}, None
        with open(self.path, errors="replace") as f:
            for line in f:
                toks = parse(line)
                if toks is None:
                    continue
                if line.startswith("end "):
                    self.end = toks
                else:
                    p = dict(toks).get("pass", "")
                    if p.isdigit():
                        self.rows[int(p)] = toks
        if not self.rows and self.end is None:
            raise ValueError(f"{self.path}: no `S pass=N` or `end` state line")
        self.passes = sorted(self.rows)

    @property
    def replay(self):
        stem = self.path.name[:-len(".log")] if self.path.name.endswith(".log") else self.path.stem
        if stem == "probe":
            stem = self.path.parent.name + "/probe"
        elif self.path.parent.name.startswith(RUN_PREFIXES):
            stem = f"{self.path.parent.name}/{stem}"
        return stem

    def end_pass(self):
        p = dict(self.end or []).get("pass", "")
        return int(p) if p.isdigit() else None

    def at(self, where):
        """(label, tokens) of the state line at `where` ("end" or a pass). KeyError names the samples around a missing pass."""
        if where == "end":
            if self.end is None:
                raise KeyError(f"{self.path}: no `end` line")
            return f"end line (pass {self.end_pass()})", self.end
        p = int(where)
        if p in self.rows:
            return f"pass {p} (exact sample)", self.rows[p]
        before = [q for q in self.passes if q < p]
        after = [q for q in self.passes if q > p]
        near = ", ".join(str(q) for q in (before[-1:] + after[:1])) or "none"
        span = f"{self.passes[0]}..{self.passes[-1]}" if self.passes else "none"
        raise KeyError(f"{self.path}: pass {p} is not sampled (nearest samples {near}; samples {span}"
                       + (f", end line at {self.end_pass()}" if self.end else "") + "): cite a capture that holds it")


def fields(toks):
    """{key: value or tuple of values} with a note of the repeats: (dict, tokens, distinct, [(key, n, same)])."""
    vals = {}
    for k, v in toks:
        vals.setdefault(k, []).append(v)
    reps = [(k, len(v), len(set(v)) == 1) for k, v in vals.items() if len(v) > 1]
    flat = {k: (v[0] if len(set(v)) == 1 else tuple(v)) for k, v in vals.items()}
    return flat, len(toks), len(vals), reps


def describe_fields(name, toks):
    _, n, d, reps = fields(toks)
    rep = "; ".join(f"{k} x{c}" + (", same value" if same else ", values differ") for k, c, same in reps) or "none"
    return f"{name}: {n} key=value tokens, {d} distinct keys (repeated: {rep})"


def show(v):
    return "/".join(v) if isinstance(v, tuple) else v


def compare(ta, tb, drop=(), allow=ALLOW):
    """{'shared', 'only_a', 'only_b', 'equal', 'differ': [(k, va, vb)], 'bad': [k]} on the shared keys minus `drop`."""
    fa, fb = fields(ta)[0], fields(tb)[0]
    drop = set(drop)
    shared = sorted((fa.keys() & fb.keys()) - drop, key=list(fa).index)
    differ = [(k, fa[k], fb[k]) for k in shared if fa[k] != fb[k]]
    return {"shared": shared, "only_a": [k for k in fa if k not in fb and k not in drop],
            "only_b": [k for k in fb if k not in fa and k not in drop], "dropped": sorted(drop & (fa.keys() | fb.keys())),
            "equal": len(shared) - len(differ), "differ": differ, "bad": [k for k, _, _ in differ if k not in allow]}


def verdict(c, allow):
    if c["bad"]:
        return f"fails: {', '.join(c['bad'])} differ{'s' if len(c['bad']) == 1 else ''} outside the allowed set ({', '.join(allow)})"
    return f"holds (differences only in the allowed set: {', '.join(allow)})"


def cmd_state(a):
    (pa, wa), (pb, wb) = (split_at(x) for x in (a.a, a.b))
    A, B = Capture(pa), Capture(pb)
    la, ta = A.at(wa)
    lb, tb = B.at(wb)
    c = compare(ta, tb, a.drop, a.allow)
    out = [f"State comparison (tools/statecmp.py state; the record marker is not a field):",
           f"- A: replay `{A.replay}` ({A.path}), {la}",
           f"- B: replay `{B.replay}` ({B.path}), {lb}",
           "- " + describe_fields("A", ta), "- " + describe_fields("B", tb),
           f"- Shared keys compared: {len(c['shared'])}; only in A (not compared): {', '.join(c['only_a']) or 'none'}; "
           f"only in B (not compared): {', '.join(c['only_b']) or 'none'}" + (f"; dropped: {', '.join(c['dropped'])}" if c["dropped"] else ""),
           f"- Equal: {c['equal']} of {len(c['shared'])}; differ ({len(c['differ'])}): "
           + (", ".join(f"{k} {show(x)} -> {show(y)}" for k, x, y in c["differ"]) or "none"),
           f"- State identity: {verdict(c, a.allow)}"]
    print("\n".join(out))
    return 1 if c["bad"] else 0


def cmd_checkpoints(a):
    A, B = Capture(a.a), Capture(a.b)
    print(f"Checkpoints (tools/statecmp.py checkpoints): A = replay `{A.replay}` ({A.path}), B = replay `{B.replay}` ({B.path}); "
          f"allowed differences: {', '.join(a.allow)}" + (f"; dropped: {', '.join(a.drop)}" if a.drop else ""))
    print("\n| pass | A | B | shared keys | differ | identity |\n|---|---|---|---|---|---|")
    rc, errors = 0, []
    for p in a.passes:
        cells, toks = [], []
        for cap in (A, B):
            try:
                toks.append(cap.at(str(p))[1])
                cells.append("exact")
            except KeyError as e:
                errors.append(str(e).strip("'\""))
                cells.append("not sampled")
        if len(toks) < 2:
            print(f"| {p} | {cells[0]} | {cells[1]} | - | - | - |")
            rc = 1
            continue
        c = compare(toks[0], toks[1], a.drop, a.allow)
        diff = ", ".join(f"{k} {show(x)} -> {show(y)}" for k, x, y in c["differ"]) or "none"
        print(f"| {p} | exact | exact | {len(c['shared'])} | {diff} | {'fails: ' + ', '.join(c['bad']) if c['bad'] else 'holds'} |")
        rc |= 1 if c["bad"] else 0
    for e in errors:
        print(f"statecmp: {e}")
    return rc


def holds_state(path):
    with open(path, errors="replace") as f:
        return any(parse(line) is not None for line in f)


def pairs(a, b):
    pa, pb = Path(a), Path(b)
    if pa.is_dir() != pb.is_dir():
        raise ValueError("lines: give two files or two folders")
    if not pa.is_dir():
        return [(pa, pb)], [], []
    def caps(d):                                     # by replay name; a `.jev` before a `.log` of the same name
        out = {}
        for f in sorted(d.iterdir(), key=lambda f: (f.stem, f.suffix != ".jev")):
            if f.suffix in (".jev", ".log") and f.stem not in out and holds_state(f):
                out[f.stem] = f
        return out
    na, nb = caps(pa), caps(pb)
    return [(na[n], nb[n]) for n in sorted(na.keys() & nb.keys())], sorted(na.keys() - nb.keys()), sorted(nb.keys() - na.keys())


def cmd_lines(a):
    both, only_a, only_b = pairs(a.a, a.b)
    print(f"Line comparison (tools/statecmp.py lines): A = {a.a}, B = {a.b}; every pass both sampled; "
          f"raw = the whole line, shared = the keys both lines hold" + (f" minus {', '.join(a.drop)}" if a.drop else ""))
    print("\n| replay | A lines | B lines | common passes | equal raw | equal on shared keys | differ | first difference | keys not compared |"
          "\n|---|---|---|---|---|---|---|---|---|")
    for fa, fb in both:
        A, B = Capture(fa), Capture(fb)
        common = sorted(A.rows.keys() & B.rows.keys())
        raw = sum(1 for p in common if A.rows[p] == B.rows[p])
        first, nd, apart = "none", 0, set()
        for p in common:
            c = compare(A.rows[p], B.rows[p], a.drop, ())
            apart |= {f"{k} (A only)" for k in c["only_a"]} | {f"{k} (B only)" for k in c["only_b"]}
            if c["differ"]:
                nd += 1
                if first == "none":
                    first = f"{p}: " + ", ".join(k for k, _, _ in c["differ"][:6]) + (" ..." if len(c["differ"]) > 6 else "")
        print(f"| {A.replay} | {len(A.rows):,} | {len(B.rows):,} | {len(common):,} | {raw:,} | {len(common) - nd:,} | {nd:,} | {first} | "
              f"{', '.join(sorted(apart)) or 'none'} |")
    for n in only_a:
        print(f"statecmp: note: {n} only in A")
    for n in only_b:
        print(f"statecmp: note: {n} only in B")
    return 0


def split_at(spec):
    head, sep, tail = spec.rpartition("@")
    if sep and (tail == "end" or tail.isdigit()):
        return head, tail
    return spec, "end"


def keys(s):
    return tuple(k for k in s.split(",") if k)


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    sub = ap.add_subparsers(dest="cmd", required=True)
    for name in ("state", "checkpoints", "lines"):
        p = sub.add_parser(name)
        p.add_argument("a")
        p.add_argument("b")
        p.add_argument("--drop", type=keys, default=(), help="keys left out of the comparison (named in the output)")
        if name != "lines":
            p.add_argument("--allow", type=keys, default=ALLOW, help="keys that may differ (default: hp,pass,rand_calls)")
        if name == "checkpoints":
            p.add_argument("--pass", dest="passes", type=int, action="append", required=True)
    a = ap.parse_args(argv)
    try:
        return {"state": cmd_state, "checkpoints": cmd_checkpoints, "lines": cmd_lines}[a.cmd](a)
    except KeyError as e:
        print(f"statecmp: {str(e).strip(chr(34) + chr(39))}", file=sys.stderr)
        return 1
    except (OSError, ValueError) as e:
        print(f"statecmp: {e}", file=sys.stderr)
        return 2


if __name__ == "__main__":
    sys.exit(main())
