#!/usr/bin/env python3
"""Route lint: what reviews kept finding by reading in new route entries, checked from the release manifest instead.

  .venv/bin/python tools/routelint.py --range BASE [HEAD] [--fix] [--report FILE]
                                                                     the entries whose manifest entry or press files the range changed (HEAD omitted: up to the working tree)
  .venv/bin/python tools/routelint.py --all [--fix]                  every entry that has press files (the backlog)
  .venv/bin/python tools/routelint.py --entry ID [--entry ID ...]    named entries

Reads `config/release_milestones.yaml` and the press files it names (`press_file`, `press_files`). One line per finding,
`routelint: [RULE] FILE:LINE: what and the fix`, then a summary; exit 0 clean, 1 findings, 2 usage or an unreadable manifest.

  [F1] inherited forges   A press file's header must say which forged cards its route stands on: one comment line
                          `# Inherited forges: ID (field, ...); ID (...)`, nearest ancestor first, or `# Inherited forges: none`.
                          The ancestors are the entry's `start` chain; one forges when its `card` sets any of stage, entry, pos, car,
                          chapter, set_flags, clear_flags, equipment or player_bytes (tools/pc/forge_census.py's list). A file several
                          entries play gets all their forging ancestors. `--fix` writes the line (a header comment is not part of
                          `input_sha256`, which hashes the presses only). 2026-11-15: at least six reviews in five days asked for this
                          disclosure in words (pcplay51, 58, 59, 61; segroute88, 90).
  [E1] end checked        An entry's last check must be at or after its last `pass:` press (120 passes of slack): a route whose checks all sit in a prefix
                          passes whatever its later inputs do (pcplay12 review: six milestones checked only the state route-uptown covers).
  [B1] inside the frames  No `pass:N` press beyond the entry's `frames`: the run ends there and the press never fires (pcplay9 review).
  [R1] the whole range    With `--report FILE` (a coder's report): the report's review range (`BASE..TIP` on its first line that says
                          "review range") must be inside `--range`: a finding when `--range` starts after the report's BASE (a
                          descendant of it), or stops before its TIP (`--range` HEAD given and TIP not in it). A narrower range picks
                          fewer entries, so the lint passes over what the review reads (2026-11-17 review round, speedup item 6). A
                          report without a review range, or with a revision git cannot resolve, gets a `routelint: note:` line only.

Tests: tests/test_routelint.py. Coders run it with `--range BASE HEAD` before the report; reviewers take its output as findings.
"""
import argparse
import re
import subprocess
import sys
from pathlib import Path

import yaml

ROOT = Path(__file__).resolve().parents[1]
MANIFEST = "config/release_milestones.yaml"
FORGE = ("stage", "entry", "pos", "car", "chapter", "set_flags", "clear_flags", "equipment", "player_bytes")   # tools/pc/forge_census.py FORGE
LINE_RE = re.compile(r"^# Inherited forges:\s*(.*?)\s*$")
PASS_RE = re.compile(r"^pass:(\d+)\s")
END_SLACK = 120      # [E1]: a last check this few passes before the last press still checks the end (a route often ends on a held press)


def forged_fields(entry):
    card = entry.get("card") or {}
    return [k for k in FORGE if k in card]


def route_files(entry):
    return list(entry.get("press_files") or ([entry["press_file"]] if entry.get("press_file") else []))


def inherited(entry, by_id):
    """[(ancestor id, forged fields)] up the `start` chain, nearest first (a missing or looping start ends it)."""
    out, seen, cur = [], {entry["id"]}, entry.get("start", "new_game")
    while cur in by_id and cur not in seen:
        seen.add(cur)
        fields = forged_fields(by_id[cur])
        if fields:
            out.append((cur, fields))
        cur = by_id[cur].get("start", "new_game")
    return out


def forge_line(forges):
    return "# Inherited forges: " + ("; ".join(f"{i} ({', '.join(f)})" for i, f in forges) or "none")


def expected_lines(entries):
    """{press file: the header line it must carry}: the forging ancestors of every entry that plays the file."""
    by_id = {e["id"]: e for e in entries}
    per_file = {}
    for e in entries:
        for f in route_files(e):
            bucket = per_file.setdefault(f, [])
            bucket += [x for x in inherited(e, by_id) if x not in bucket]
    return {f: forge_line(v) for f, v in per_file.items()}


def press_passes(text):
    """[(pass, line number)] of the file's `pass:N` presses."""
    return [(int(m.group(1)), i) for i, line in enumerate(text.splitlines(), 1) if (m := PASS_RE.match(line))]


def fix_header(text, want):
    """The file's text with the forge line set: replaced where one stands, else added after the leading comment block."""
    lines = text.split("\n")
    for i, line in enumerate(lines):
        if LINE_RE.match(line):
            lines[i] = want
            return "\n".join(lines)
    n = 0
    while n < len(lines) and lines[n].startswith("#"):
        n += 1
    return "\n".join(lines[:n] + [want] + lines[n:])


def lint(entries, chosen, root=ROOT, fix=False):
    """-> [(rule, file, line, text)] for the entries whose ids are in `chosen`."""
    want = expected_lines(entries)
    users = {}
    for e in entries:
        for f in route_files(e):
            users.setdefault(f, []).append(e)
    out, texts = [], {}
    for e in entries:
        if e["id"] not in chosen:
            continue
        for f in route_files(e):
            if f in texts:
                continue
            try:
                texts[f] = text = (root / f).read_text()
            except OSError as err:
                texts[f] = ""
                out.append(("F1", f, 1, f"entry {e['id']}: cannot read its press file ({err.strerror})"))
                continue
            have = [(i, m.group(0).rstrip()) for i, line in enumerate(text.splitlines(), 1) if (m := LINE_RE.match(line))]
            if len(have) == 1 and have[0][1] == want[f]:
                pass
            elif fix:
                (root / f).write_text(fix_header(text, want[f]))
            elif not have:
                out.append(("F1", f, 1, f'the header lacks the line "{want[f]}" (entry {e["id"]}; --fix writes it)'))
            elif len(have) > 1:
                out.append(("F1", f, have[1][0], f'{len(have)} "# Inherited forges:" lines; keep one: "{want[f]}"'))
            else:
                out.append(("F1", f, have[0][0], f'the header says "{have[0][1]}", the manifest\'s start chain says "{want[f]}" (--fix writes it)'))
            # [B1] against the longest entry that plays the file: a card entry may stop a shared file early on purpose
            passes, frames = press_passes(text), [u["frames"] for u in users[f] if isinstance(u.get("frames"), int)]
            if passes and frames and len(frames) == len(users[f]) and max(passes)[0] > max(frames):
                top, line = max(passes)
                out.append(("B1", f, line, f"press at pass {top} is beyond the frames of every entry that plays the file (the longest: {max(frames)}): "
                            "it never fires (raise that entry's frames or cut the press)"))
        if not route_files(e):
            continue
        frames = e.get("frames") if isinstance(e.get("frames"), int) else None
        played = [(p, line, f) for f in route_files(e) for p, line in press_passes(texts.get(f, "")) if frames is None or p <= frames]
        checks = [c.get("pass", 0) for c in e.get("checks") or [] if isinstance(c, dict)]
        if not checks:
            out.append(("E1", MANIFEST, 1, f"entry {e['id']} has press files and no check: add one at its end"
                        + (f" (pass {max(played)[0]} or later)" if played else "")))
        elif played and max(checks) < max(played)[0] - END_SLACK:
            top, line, f = max(played)
            out.append(("E1", f, line, f"entry {e['id']}: its last check is at pass {max(checks)}, its last press at pass {top}: nothing checks the "
                        f"route's end (add a check at pass {top} or later)"))
    return out


def git(root, *args):
    r = subprocess.run(["git", *args], cwd=root, capture_output=True, text=True)
    if r.returncode != 0:
        raise SystemExit(f"routelint: git {' '.join(args)}: {r.stderr.strip()}")
    return r.stdout


def changed_ids(entries, root, base, head):
    """The ids whose manifest entry or press files differ between BASE and HEAD (None: the working tree)."""
    names = set(git(root, "diff", "--name-only", base, *([head] if head else [])).split())
    old = {e["id"]: e for e in (yaml.safe_load(git(root, "show", f"{base}:{MANIFEST}")) or {}).get("milestones", [])} if MANIFEST in names else None
    return {e["id"] for e in entries if route_files(e) and (set(route_files(e)) & names or (old is not None and old.get(e["id"]) != e))}


RANGE_RE = re.compile(r"([0-9A-Za-z_./^~-]+)\.\.([0-9A-Za-z_./^~-]+)")


def report_range(text):
    """The (BASE, TIP) of a report's first line that says "review range" and holds `A..B`, else None."""
    for line in text.splitlines():
        if re.search(r"review range", line, re.I):
            m = RANGE_RE.search(line.replace("`", " "))
            if m:
                return m.group(1), m.group(2)
    return None


def range_check(root, report, base, head):
    """-> ([(rule, file, line, text)], [notes]): [R1] when --range BASE [HEAD] is narrower than the report's review range."""
    try:
        got = report_range(Path(report).read_text(errors="replace"))
    except OSError as e:
        return [], [f"{report}: {e.strerror}"]
    if not got:
        return [], [f"{report} names no review range (`BASE..TIP` on a line that says \"review range\"); [R1] not checked"]

    def rev(r):
        p = subprocess.run(["git", "rev-parse", "--verify", "--quiet", r + "^{commit}"], cwd=root, capture_output=True, text=True)
        return p.stdout.strip() if p.returncode == 0 else None

    def ancestor(a, b):
        return subprocess.run(["git", "merge-base", "--is-ancestor", a, b], cwd=root, capture_output=True).returncode == 0
    rbase, rtip, lbase = rev(got[0]), rev(got[1]), rev(base)
    lhead = rev(head) if head else None
    if None in (rbase, rtip, lbase) or (head and not lhead):
        return [], [f"git cannot resolve {got[0]}..{got[1]} (the report) or {base}{'..' + head if head else ''} (--range); [R1] not checked"]
    found, line = [], next(i for i, x in enumerate(Path(report).read_text(errors="replace").splitlines(), 1) if re.search(r"review range", x, re.I))
    if lbase != rbase and ancestor(rbase, lbase):
        found.append(("R1", report, line, f"--range starts at {base}, after the review range's BASE {got[0]}: run `--range {got[0]} {head or got[1]}`"))
    if lhead and not ancestor(rtip, lhead):
        found.append(("R1", report, line, f"--range stops at {head}, before the review range's tip {got[1]}: run `--range {base} {got[1]}`"))
    return found, []


def main(argv=None, root=ROOT):
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    g = ap.add_mutually_exclusive_group(required=True)
    g.add_argument("--range", nargs="+", metavar=("BASE", "HEAD"))
    g.add_argument("--all", action="store_true")
    g.add_argument("--entry", action="append", metavar="ID")
    ap.add_argument("--fix", action="store_true", help="write the [F1] header lines")
    ap.add_argument("--report", metavar="FILE", help="with --range: [R1], the range must cover the report's review range")
    a = ap.parse_args(argv)
    root = Path(root)
    try:
        if a.range and len(a.range) > 2:
            raise ValueError("--range takes BASE and at most HEAD")
        if a.report and not a.range:
            raise ValueError("--report goes with --range")
        text = (root / MANIFEST).read_text()         # the checked-out tree is what is linted; --range only chooses the entries
        entries = (yaml.safe_load(text) or {}).get("milestones")
        if not isinstance(entries, list) or not all(isinstance(e, dict) and "id" in e for e in entries):
            raise ValueError(f"{MANIFEST}: no `milestones` list of entries with ids")
    except (OSError, ValueError, yaml.YAMLError) as e:
        print(f"routelint: {e}", file=sys.stderr)
        return 2
    if a.all:
        chosen = {e["id"] for e in entries if route_files(e)}
    elif a.entry:
        chosen = set(a.entry)
        unknown = chosen - {e["id"] for e in entries}
        if unknown:
            print(f"routelint: no such entry: {', '.join(sorted(unknown))}", file=sys.stderr)
            return 2
    else:
        chosen = changed_ids(entries, root, a.range[0], a.range[1] if len(a.range) == 2 else None)
    found = lint(entries, chosen, root, a.fix)
    if a.report:
        more, notes = range_check(root, a.report, a.range[0], a.range[1] if len(a.range) == 2 else None)
        found += more
        for n in notes:
            print(f"routelint: note: {n}")
    for rule, f, line, text in found:
        print(f"routelint: [{rule}] {f}:{line}: {text}")
    n = sum(1 for e in entries if e["id"] in chosen)
    print(f"routelint: {len(found)} finding{'s' if len(found) != 1 else ''} in {n} entr{'ies' if n != 1 else 'y'}"
          + (" (after --fix)" if a.fix else ""))
    return 1 if found else 0


if __name__ == "__main__":
    sys.exit(main())
