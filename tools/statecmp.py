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
               fields"), the shared keys (named), the keys only one side has, the equal and the differing fields, and the
               state-identity verdict.
  checkpoints  The same at each `--pass` in both captures: one table row per pass, with the shared and one-sided keys named.
  lines        Every pass both captures sampled, compared line by line; A and B are files or folders (folders pair their
               captures by name, a `.jev` before a `.log`, files with no state line skipped: the children of two re-rooted
               cards). One table row per pair: lines on each side, common passes, lines equal raw (the line's text, byte for
               byte but the line end), lines equal as tokens (the same key=value tokens in order: spacing and non-field words
               ignored), lines equal on the shared keys, differing lines and the first difference (pass and fields). Raw
               equality compares the line's bytes, not a decoded copy (m7-retrolint4fix review, finding 5). Keys
               only one side has are left out of the shared-key count and named, so a schema change is not counted as a
               difference (segroute113fix review: 0 raw matches, the published counts came from the shared keys). Two folders
               with no capture in common, or a folder with none, exit 2; so does a pair with no pass in common (finding 4:
               two captures sampled at disjoint passes compared zero rows and exited 0).

State identity (user 2026-11-17, docs/lane-rules-route.md "State identity" [R3]): a re-rooted card may differ from the card it
replaces only in life, the save pass and rand_calls: `--allow` defaults to `hp,pass,rand_calls`, and every other key must be on
both sides and match. A key only one side has (outside the allowed set) fails the identity, named: a missing field is missing
evidence, not a match (m7-retrolint4 review, finding 4). `--drop` removes keys from the comparison explicitly (named in the
output as dropped), e.g. a field a newer probe added.

The live `pieces` wear (user 2026-11-19, m7-e7retire1): `pieces` may differ too, but only when the saved piece bytes match and
every child card replays. `state` and `checkpoints` allow it only with all of `--cards OLD.mcd NEW.mcd` (the two cards' save
images, sealed and valid, must be byte-equal over the stage window records' saved states, image +0x480..+0x127F, `Stage_choice_words`:
docs/playthrough/README.md, E3) and `--children RESULTS.json --card ID` (a release-check results.json, clean tree, in which every
entry of the manifest, `--manifest`, default config/release_milestones.yaml, whose `start` is ID passed; at least one; and
each such row's `start_card_sha256` is NEW.mcd's sha256, so the children are replays of the new card: m7-e7retire1fix). Without
them, or with a condition unmet (named), a differing `pieces` fails the identity as before; `--allow pieces` is a usage error.

No verdict without evidence (m7-retrolint4fix review, finding 4): a compared state line must hold at least one field outside
--drop on each side, and a state/checkpoints identity that would hold needs at least one shared key outside --allow (two `end
complete` lines, or two lines sharing only hp/pass/rand_calls, prove nothing; a failing identity is reported as it is); lines needs a shared key on every compared pass. Each state line (`S `, `end `) is
decoded strictly as UTF-8: an undecodable one is an error naming the file and line, never a replaced guess (finding 5). A state
field with an empty key or value (`stage=`, `=3`), or an `S` line without a numeric pass, is an error naming the capture and line
(exit 2): an empty value is no evidence, so it can neither match nor stand as a shared key (m7-retrolint4fix2 review, finding 6).

Exit: 0 (state, checkpoints: every pass sampled and the identity holds; lines: every pair compared), 1 (a pass not sampled, or the
identity fails), 2 (usage; a capture missing, unreadable, undecodable or holding no state line; no comparable field or no common
pass). No input is ever a pass. Tests: tests/test_statecmp.py.

The first output line says: "advisory: no finding is not proof; the reviewer and the gate decide".
"""
import argparse
import sys
from pathlib import Path

ADVISORY = "advisory: no finding is not proof; the reviewer and the gate decide"     # the first output line (m7-retrolint4fix3 brief)

ALLOW = ("hp", "pass", "rand_calls")
PIECES = "pieces"                                    # the live wear field the 2026-11-19 ruling allows under its conditions
SAVED_PIECES = (0x480, 0x1280)                       # save image +0x480..+0x127F: Stage_choice_words, the stage window records' states
MANIFEST = Path(__file__).resolve().parents[1] / "config/release_milestones.yaml"
RUN_PREFIXES = ("run-", "farm-")


class NoEvidence(ValueError):
    """A comparison with nothing to compare: exit 2."""


def parse(line):
    """[(key, value)] of a state line's key=value tokens, in order (repeats kept), or None if it is not one."""
    if not (line.startswith("S ") or line.startswith("end ")):
        return None
    return [tuple(t.split("=", 1)) for t in line.split()[1:] if "=" in t]


class Capture:
    def __init__(self, path):
        self.path = Path(path)
        self.rows, self.raw, self.end = {}, {}, None
        with open(self.path, "rb") as f:
            for n, raw in enumerate(f, 1):
                if not (raw.startswith(b"S ") or raw.startswith(b"end ")):
                    continue
                try:
                    line = raw.decode("utf-8")
                except UnicodeDecodeError as e:
                    raise ValueError(f"{self.path}:{n}: a state line is not UTF-8 ({e.reason} at byte {e.start})")
                toks = parse(line)
                empty = [f"{k}={v}" for k, v in toks if not k or not v]
                if empty:
                    raise ValueError(f"{self.path}:{n}: a state field with an empty key or value ({', '.join(empty[:3])}): "
                                     "an empty field is no evidence")
                if line.startswith("end "):
                    self.end = toks
                else:
                    p = dict(toks).get("pass", "")
                    if not p.isdigit():
                        raise ValueError(f"{self.path}:{n}: an `S` sample with no numeric pass")
                    self.rows[int(p)] = toks
                    self.raw[int(p)] = raw.rstrip(b"\r\n")           # raw equality: the bytes, never a decoded copy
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


def card_image(path):
    """The one valid game save image of a card file (tools/pc/savesum_check.py); ValueError otherwise."""
    sys.path.insert(0, str(Path(__file__).resolve().parent / "pc"))
    import savesum_check as sums
    card = Path(path).read_bytes()
    rows = sums.check_card(card, None)
    if len(rows) != 1:
        raise ValueError(f"{path}: {len(rows)} game saves on the card, need exactly one")
    if rows[0][1]:
        raise ValueError(f"{path}: the save's checksums are invalid")
    start = next(k for n, k in sums.entries(card) if n == rows[0][0]) * sums.BLOCK
    return card[start:start + sums.IMAGE]


def pieces_ruling(a):
    """(None, why-not) when the 2026-11-19 conditions are not shown, else (summary, None). ValueError on unreadable input."""
    given = [a.cards is not None, a.children is not None, a.card is not None]
    if not any(given):
        return None, "no --cards/--children/--card given"
    if not all(given):
        raise ValueError("the pieces ruling needs all of --cards OLD NEW, --children RESULTS.json and --card ID")
    lo, hi = SAVED_PIECES
    ia, ib = (card_image(p) for p in a.cards)
    if len(ia) < hi or len(ib) < hi:
        raise ValueError("a save image is shorter than the saved piece states")
    diff = [i for i in range(lo, hi) if ia[i] != ib[i]]
    if diff:
        return None, f"saved piece bytes differ at {len(diff)} offset(s) of +{lo:#x}..+{hi - 1:#x} (first +{diff[0]:#x})"
    import json
    import yaml
    res = json.loads(Path(a.children).read_text())
    if res.get("dirty"):
        return None, f"{a.children}: the run's tree was dirty ({', '.join(res['dirty'][:3])})"
    rows = {r["id"]: r for r in res.get("results", [])}
    passed = {k: r.get("pass") is True for k, r in rows.items()}
    kids = [m["id"] for m in yaml.safe_load(Path(a.manifest).read_text())["milestones"] if m.get("start") == a.card]
    if not kids:
        return None, f"no entry of {a.manifest} starts from {a.card}"
    missing = [k for k in kids if k not in passed]
    failing = [k for k in kids if passed.get(k) is False]
    if missing or failing:
        return None, "children not replayed: " + "; ".join(x for x in (
            f"not run: {', '.join(missing)}" if missing else "", f"failed: {', '.join(failing)}" if failing else "") if x)
    # m7-e7retire1fix: the children must be replays of NEW itself. Each result row records the sha256 of the start card it loaded
    # (tools/pc/release_check.py, `start_card_sha256`); a run of the old card, or one from before that field, grants nothing.
    import hashlib
    want = hashlib.sha256(Path(a.cards[1]).read_bytes()).hexdigest()
    unbound = [k for k in kids if not rows[k].get("start_card_sha256")]
    other = [k for k in kids if rows[k].get("start_card_sha256") and rows[k]["start_card_sha256"] != want]
    if unbound or other:
        return None, "children not replays of NEW (" + Path(a.cards[1]).name + f", sha256 {want[:12]}): " + "; ".join(x for x in (
            f"no start-card identity recorded: {', '.join(unbound)}" if unbound else "",
            "started from another card: " + ", ".join(f"{k} ({rows[k]['start_card_sha256'][:12]})" for k in other) if other else "") if x)
    return (f"saved piece bytes +{lo:#x}..+{hi - 1:#x} equal in both cards; all {len(kids)} children of {a.card} pass in "
            f"{a.children} (revision {str(res.get('revision', '?'))[:12]}), each started from NEW (sha256 {want[:12]})"), None


def allowed(a):
    """The allowed set, with `pieces` added when the 2026-11-19 ruling's conditions hold; and the ruling's note line."""
    if PIECES in a.allow:
        raise ValueError("--allow pieces: the live wear may differ only under the 2026-11-19 ruling (--cards, --children, --card)")
    ok, why = pieces_ruling(a)
    if ok:
        return tuple(a.allow) + (PIECES,), f"pieces ruling (user 2026-11-19): holds: {ok}"
    return tuple(a.allow), f"pieces ruling (user 2026-11-19): not applied: {why}"


def show(v):
    return "/".join(v) if isinstance(v, tuple) else v


def compare(ta, tb, drop=(), allow=ALLOW):
    """{'shared', 'only_a', 'only_b', 'equal', 'differ': [(k, va, vb)], 'bad': [k], 'missing': [k]} on the keys minus `drop`.
    `bad`: shared keys that differ outside `allow`; `missing`: keys one side lacks outside `allow`."""
    fa, fb = fields(ta)[0], fields(tb)[0]
    drop = set(drop)
    shared = sorted((fa.keys() & fb.keys()) - drop, key=list(fa).index)
    differ = [(k, fa[k], fb[k]) for k in shared if fa[k] != fb[k]]
    return {"shared": shared, "only_a": [k for k in fa if k not in fb and k not in drop],
            "only_b": [k for k in fb if k not in fa and k not in drop], "dropped": sorted(drop & (fa.keys() | fb.keys())),
            "equal": len(shared) - len(differ), "differ": differ, "bad": [k for k, _, _ in differ if k not in allow],
            "missing": [k for k in list(fa) + [k for k in fb if k not in fa] if (k in fa) != (k in fb) and k not in drop and k not in allow]}


def need_evidence(c, ta, tb, where, allow=()):
    """NoEvidence when a side has no field outside --drop, or the sides share none outside `allow`."""
    for side, toks in (("A", ta), ("B", tb)):
        if not set(fields(toks)[0]) - set(c["dropped"]):
            raise NoEvidence(f"{where}: {side}'s state line has no field" + (" outside --drop" if c["dropped"] else "")
                             + ": nothing to compare")
    if not set(c["shared"]) - set(allow):
        raise NoEvidence(f"{where}: no shared key" + (f" outside the allowed set ({', '.join(allow)})" if allow else "")
                         + f" (shared: {', '.join(c['shared']) or 'none'}): the comparison holds no evidence")


def failed(c):
    return bool(c["bad"] or c["missing"])


def verdict(c, allow):
    why = []
    if c["bad"]:
        why.append(f"{', '.join(c['bad'])} differ{'s' if len(c['bad']) == 1 else ''} outside the allowed set ({', '.join(allow)})")
    if c["missing"]:
        why.append(f"{', '.join(c['missing'])} on one side only (missing evidence: --drop names a field left out on purpose)")
    if why:
        return "fails: " + "; ".join(why)
    return f"holds (differences only in the allowed set: {', '.join(allow)})"


def keyset(c):
    """The shared and one-sided keys, named, and the explicit exclusions."""
    return (f"shared ({len(c['shared'])}): {', '.join(c['shared']) or 'none'}; only in A: {', '.join(c['only_a']) or 'none'}; "
            f"only in B: {', '.join(c['only_b']) or 'none'}" + (f"; dropped (--drop): {', '.join(c['dropped'])}" if c["dropped"] else ""))


def cmd_state(a):
    (pa, wa), (pb, wb) = (split_at(x) for x in (a.a, a.b))
    A, B = Capture(pa), Capture(pb)
    la, ta = A.at(wa)
    lb, tb = B.at(wb)
    allow, note = allowed(a)
    c = compare(ta, tb, a.drop, allow)
    if not failed(c):                                # a fail stands on its own; a pass needs evidence
        need_evidence(c, ta, tb, f"state {la} / {lb}", allow)
    out = [f"State comparison (tools/statecmp.py state; the record marker is not a field):",
           f"- A: replay `{A.replay}` ({A.path}), {la}",
           f"- B: replay `{B.replay}` ({B.path}), {lb}",
           "- " + describe_fields("A", ta), "- " + describe_fields("B", tb),
           f"- Keys: {keyset(c)}",
           f"- Equal: {c['equal']} of {len(c['shared'])}; differ ({len(c['differ'])}): "
           + (", ".join(f"{k} {show(x)} -> {show(y)}" for k, x, y in c["differ"]) or "none"),
           f"- State identity: {verdict(c, allow)}"]
    if any(k == PIECES for k, _, _ in c["differ"]) or allow != tuple(a.allow) or a.cards is not None:
        out.append(f"- {note}")
    print("\n".join(out))
    return 1 if failed(c) else 0


def cmd_checkpoints(a):
    A, B = Capture(a.a), Capture(a.b)
    allow, note = allowed(a)
    print(f"Checkpoints (tools/statecmp.py checkpoints): A = replay `{A.replay}` ({A.path}), B = replay `{B.replay}` ({B.path}); "
          f"allowed differences: {', '.join(allow)}" + (f"; dropped: {', '.join(a.drop)}" if a.drop else ""))
    print(note)
    print("\n| pass | A | B | keys | differ | identity |\n|---|---|---|---|---|---|")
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
        c = compare(toks[0], toks[1], a.drop, allow)
        if not failed(c):
            need_evidence(c, toks[0], toks[1], f"checkpoints pass {p}", allow)
        diff = ", ".join(f"{k} {show(x)} -> {show(y)}" for k, x, y in c["differ"]) or "none"
        print(f"| {p} | exact | exact | {keyset(c)} | {diff} | {verdict(c, allow).split(' (')[0] if not failed(c) else verdict(c, allow)} |")
        rc |= 1 if failed(c) else 0
    for e in errors:
        print(f"statecmp: {e}")
    return rc


def holds_state(path):
    with open(path, "rb") as f:
        return any(line.startswith((b"S ", b"end ")) for line in f)


def pairs(a, b):
    pa, pb = Path(a), Path(b)
    if pa.is_dir() != pb.is_dir():
        raise ValueError("lines: give two files or two folders")
    if not pa.is_dir():
        return [(pa, pb)], [], []
    for d in (pa, pb):
        if not d.exists():
            raise OSError(f"no such folder: {d}")
    def caps(d):                                     # by replay name; a `.jev` before a `.log` of the same name
        out = {}
        for f in sorted(d.iterdir(), key=lambda f: (f.stem, f.suffix != ".jev")):
            if f.suffix in (".jev", ".log") and f.stem not in out and holds_state(f):
                out[f.stem] = f
        return out
    na, nb = caps(pa), caps(pb)
    if not na.keys() & nb.keys():
        raise ValueError(f"lines: no capture in both {pa} ({len(na)}) and {pb} ({len(nb)}): nothing to compare")
    return [(na[n], nb[n]) for n in sorted(na.keys() & nb.keys())], sorted(na.keys() - nb.keys()), sorted(nb.keys() - na.keys())


def cmd_lines(a):
    both, only_a, only_b = pairs(a.a, a.b)
    print(f"Line comparison (tools/statecmp.py lines): A = {a.a}, B = {a.b}; every pass both sampled; "
          f"raw = the line's text, tokens = its key=value tokens in order, shared = the keys both lines hold"
          + (f" minus {', '.join(a.drop)}" if a.drop else ""))
    print("\n| replay | A lines | B lines | common passes | equal raw (text) | equal tokens | equal on shared keys | differ | first difference "
          "| keys not compared |\n|---|---|---|---|---|---|---|---|---|---|")
    empty = []
    for fa, fb in both:
        A, B = Capture(fa), Capture(fb)
        common = sorted(A.rows.keys() & B.rows.keys())
        if not common:
            span = lambda c: f"{c.passes[0]}..{c.passes[-1]}" if c.passes else "no `S` line"
            empty.append(f"{A.replay}: no pass sampled by both (A {span(A)}, B {span(B)})")
        raw = sum(1 for p in common if A.raw[p] == B.raw[p])
        tok = sum(1 for p in common if A.rows[p] == B.rows[p])
        first, nd, apart = "none", 0, set()
        for p in common:
            c = compare(A.rows[p], B.rows[p], a.drop, ())
            need_evidence(c, A.rows[p], B.rows[p], f"lines {A.replay} pass {p}")
            apart |= {f"{k} (A only)" for k in c["only_a"]} | {f"{k} (B only)" for k in c["only_b"]}
            if c["differ"]:
                nd += 1
                if first == "none":
                    first = f"{p}: " + ", ".join(k for k, _, _ in c["differ"][:6]) + (" ..." if len(c["differ"]) > 6 else "")
        print(f"| {A.replay} | {len(A.rows):,} | {len(B.rows):,} | {len(common):,} | {raw:,} | {tok:,} | {len(common) - nd:,} | {nd:,} | {first} | "
              f"{', '.join(sorted(apart)) or 'none'} |")
    for n in only_a:
        print(f"statecmp: note: {n} only in A")
    for n in only_b:
        print(f"statecmp: note: {n} only in B")
    if empty:
        raise NoEvidence("; ".join(empty) + ": nothing compared")
    return 0


def split_at(spec):
    head, sep, tail = spec.rpartition("@")
    if sep and (tail == "end" or tail.isdigit()):
        return head, tail
    return spec, "end"


def keys(s):
    return tuple(k for k in s.split(",") if k)


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0], epilog=ADVISORY)
    sub = ap.add_subparsers(dest="cmd", required=True)
    for name in ("state", "checkpoints", "lines"):
        p = sub.add_parser(name)
        p.add_argument("a")
        p.add_argument("b")
        p.add_argument("--drop", type=keys, default=(), help="keys left out of the comparison (named in the output)")
        if name != "lines":
            p.add_argument("--allow", type=keys, default=ALLOW, help="keys that may differ (default: hp,pass,rand_calls)")
            p.add_argument("--cards", nargs=2, metavar=("OLD.mcd", "NEW.mcd"), help="pieces ruling: the two cards")
            p.add_argument("--children", metavar="RESULTS.json", help="pieces ruling: a release-check results.json")
            p.add_argument("--card", metavar="ID", help="pieces ruling: the card's manifest id")
            p.add_argument("--manifest", default=MANIFEST, help="pieces ruling: the manifest naming the children")
        if name == "checkpoints":
            p.add_argument("--pass", dest="passes", type=int, action="append", required=True)
    a = ap.parse_args(argv)
    print(f"statecmp: {ADVISORY}")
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
