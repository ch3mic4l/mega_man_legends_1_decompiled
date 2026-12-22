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
  [F2] forge prose        Prose in a press file's leading comment block, or in an entry's manifest `evidence`, that claims an inherited
                          forge ("Inherited Woods 0x604 forge via ...", "the ... forge stays in this card's ancestry") while the
                          computed ancestry (as [F1]) has none, or says none is inherited ("No forge inherited", "no inherited
                          forge", "inherits no forge", "no forge on this chain") while it has one. A clause that retires the forge
                          ("is history", "retired", "no longer", "before it") claims nothing. Read clause by clause (split at `.`
                          and `;`), so "no new forge" beside an inherited one is no claim of none. 2026-11-17: ftslow2's review
                          (key2/key3 headers kept "Inherited Woods 0x604 forge" over `# Inherited forges: none` after pcplay68's
                          ancestry lost the forge).
  [E1] end checked        An entry's last check must be at or after its last `pass:` press (120 passes of slack): a route whose checks all sit in a prefix
                          passes whatever its later inputs do (pcplay12 review: six milestones checked only the state route-uptown covers).
  [B1] inside the frames  No `pass:N` press beyond the entry's `frames`: the run ends there and the press never fires (pcplay9 review).
  [R1] the whole range    With `--report FILE` (a coder's report): the report's review range (`BASE..TIP` on its first line that says
                          "review range") must be inside `--range`: a finding when `--range` starts after the report's BASE (a
                          descendant of it), or stops before its TIP (`--range` HEAD given and TIP not in it). A narrower range picks
                          fewer entries, so the lint passes over what the review reads (2026-11-17 review round, speedup item 6). A
                          report without a review range, or with a revision git cannot resolve, gets a `routelint: note:` line only.

  [V1] evidence          An `Evidence: PATH [passes A-B]: CLAIM ...` line (tools/evidence.py) in a chosen entry's press header or
                          manifest `evidence`, and, with --range, in each doc (`docs/**`) the range changed, must agree with the probe
                          log it names (life, hits, loadout, counts). Prose is not read; only those explicit lines. A press
                          file or doc that resolves outside the tree (an absolute or `..` name, a symlink to elsewhere) is a
                          finding, never read (m7-retrolint4fix2 review, finding 4). In an MJS job (MJS_NODE or MJS_JOB_ID
                          set), a log named by an absolute (or `~/`) path outside the job's tree that is not there (another
                          worktree's build/: the clone cannot hold it) prints as `routelint: unchecked [V1] ...`, no finding and
                          no pass, and the summary counts it; a log the job can read keeps the full check (m7-toolcarry8).
  [R2] committed tip      With `--report`: the lint reads the checked-out tree, so that tree must be the committed tip it speaks of:
                          a finding when the manifest, a linted press file or a scanned doc has uncommitted changes, or when `--range`'s
                          HEAD is not the checked-out HEAD.
With `--range`, a finding in a file (or a manifest entry) that only a merge brought into the range (no own first-parent commit
touched it) ends with "(imported via merge SHA "subject": account for it in the report; its owner is the branch ...)", so the report can list each imported finding and
its owner instead of fixing a file the brief may not let it edit (segroute99 review, 2026-11-17).

Tests: tests/test_routelint.py. Coders run it with `--range BASE HEAD` before the report; reviewers take its output as findings.

The first output line says: "advisory: no finding is not proof; the reviewer and the gate decide".
"""
import argparse
import re
import subprocess
import sys
from pathlib import Path

import yaml

sys.path.insert(0, str(Path(__file__).resolve().parent))
import evidence  # noqa: E402
import gitrec  # noqa: E402

ADVISORY = "advisory: no finding is not proof; the reviewer and the gate decide"     # the first output line (m7-retrolint4fix3 brief)

ROOT = Path(__file__).resolve().parents[1]
MANIFEST = "config/release_milestones.yaml"
CHARGED = "config/release_charged.yaml"     # --charged (m7-cdcharge2): the stage set-up charge overlay (the default release check's since m7-cdcharge5), entries replace by id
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


def file_forges(entries):
    """{press file: [(ancestor id, forged fields)]}: the forging ancestors of every entry that plays the file."""
    by_id = {e["id"]: e for e in entries}
    per_file = {}
    for e in entries:
        for f in route_files(e):
            bucket = per_file.setdefault(f, [])
            bucket += [x for x in inherited(e, by_id) if x not in bucket]
    return per_file


def expected_lines(entries):
    """{press file: the header line it must carry}."""
    return {f: forge_line(v) for f, v in file_forges(entries).items()}


NONE_RE = re.compile(r"\bno forges? inherited\b|\bno inherited forges?\b|\binherits? no forges?\b|\bno forges? on this chain\b|\bno forge in (?:its|the|this) ancestry\b", re.I)
SOME_RE = re.compile(r"\binherit\w*\b.*\bforge\b|\bforge\b.*\binherit\w*\b|\bforge (?:stays|remains) in (?:this|the|its) (?:card's )?ancestry\b"
                     r"|\bancestry still holds\b", re.I)
RETIRED_RE = re.compile(r"\bhistory\b|\bretired?\b|\bno longer\b|\bbefore it\b|\bformer(?:ly)?\b|\bgone\b|\bwas\b|\bno inherited\b", re.I)


def header_block(text):
    """[(line number, text without the `#`)] of the file's leading comment block, the `# Inherited forges:` line left out."""
    out = []
    for i, line in enumerate(text.splitlines(), 1):
        if not line.startswith("#"):
            break
        if not LINE_RE.match(line):
            out.append((i, line.lstrip("#").strip()))
    return out


def forge_claims(parts):
    """[(line number, "some"|"none", clause)] of the clauses in [(line, text)] that claim an inherited forge or none."""
    words = [(n, w) for n, x in parts for w in x.split()]
    out, clause = [], []

    def at(c, pos):                     # the line of the word the match starts in
        k = len(c[:pos].split()) - (0 if pos == 0 or c[pos - 1] == " " else 1)
        return clause[min(max(k, 0), len(clause) - 1)][0]
    for n, w in words + [(None, ".")]:
        if n is not None:
            clause.append((n, w))
        if clause and (n is None or w.endswith((".", ";")) and not re.fullmatch(r"(?:e\.g|i\.e|cf|vs|no)\.", w, re.I)):
            c = " ".join(x for _, x in clause)
            if m := NONE_RE.search(c):
                out.append((at(c, m.start()), "none", c))
            elif (m := SOME_RE.search(c)) and not RETIRED_RE.search(c) and not re.search(r"\bforges?:\s*none\b", c, re.I):
                out.append((at(c, m.start()), "some", c))
            clause = []
    return out


def prose_findings(where, line_of, claims, forges):
    """[F2] lines for the claims that disagree with the computed ancestry `forges`."""
    out = []
    for n, kind, c in claims:
        if kind == "some" and not forges:
            out.append(("F2", where, line_of(n), f'the prose says "{c[:110]}", the start chain has no forging ancestor '
                        "(# Inherited forges: none): drop or update the sentence"))
        elif kind == "none" and forges:
            out.append(("F2", where, line_of(n), f'the prose says "{c[:110]}", the start chain forges: {forge_line(forges)[len("# Inherited forges: "):]}'
                        ": correct the sentence"))
    return out


def manifest_line(entry_id, field, root, manifest=MANIFEST):
    """The manifest line number of `field:` inside entry `entry_id` (1 when not found)."""
    try:
        lines = (root / manifest).read_text(encoding="utf-8").splitlines()
    except OSError:
        return 1
    start = next((i for i, x in enumerate(lines) if re.match(rf"^- id: ['\"]?{re.escape(entry_id)}['\"]?\s*$", x)), None)
    if start is None:
        return 1
    for i in range(start + 1, len(lines)):
        if lines[i].startswith("- "):
            break
        if lines[i].lstrip().startswith(field + ":"):
            return i + 1
    return start + 1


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


def lint(entries, chosen, root=ROOT, fix=False, docs=(), logs_root=None, where=None, docs_rev=None):
    """-> [(rule, file, line, text)] for the entries whose ids are in `chosen`, and [V1] over the `docs` (paths in the tree).
    Press files and docs are read from `root`; the evidence logs they cite resolve against `logs_root` (default `root`): logs are
    build output, never committed, so a lint of a commit's snapshot still reads them from the worktree that made them. A press
    file or doc that cannot be read or decoded (strict UTF-8) is a finding, never skipped (m7-retrolint4fix review, finding 1).
    `where` maps an entry id to the manifest file that holds it (--charged: the overlay's ids to CHARGED; default MANIFEST)."""
    logs_root = root if logs_root is None else logs_root
    where = where or {}
    forges_of = file_forges(entries)
    want = {f: forge_line(v) for f, v in forges_of.items()}
    by_id = {e["id"]: e for e in entries}
    logs = {}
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
                texts[f] = text = inside(root, f).read_bytes().decode("utf-8")
            except (OSError, UnicodeDecodeError) as err:
                texts[f] = ""
                out.append(("F1", f, 1, f"entry {e['id']}: cannot read its press file ({unreadable(err)})"))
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
            head = header_block(text)
            out += prose_findings(f, lambda n: n, forge_claims(head), forges_of[f])
            out += [("V1", f, n, x) for n, x in evidence.check("\n".join(line for line in text.splitlines()[:max([n for n, _ in head] or [0])]), logs_root, logs)]
            # [B1] against the longest entry that plays the file: a card entry may stop a shared file early on purpose
            passes, frames = press_passes(text), [u["frames"] for u in users[f] if isinstance(u.get("frames"), int)]
            if passes and frames and len(frames) == len(users[f]) and max(passes)[0] > max(frames):
                top, line = max(passes)
                out.append(("B1", f, line, f"press at pass {top} is beyond the frames of every entry that plays the file (the longest: {max(frames)}): "
                            "it never fires (raise that entry's frames or cut the press)"))
        note, man = e.get("evidence"), where.get(e["id"], MANIFEST)
        if isinstance(note, str) and (claims := forge_claims([(1, note)])):
            line = manifest_line(e["id"], "evidence", root, man)
            out += [(r, f, n, f"entry {e['id']}: {x}") for r, f, n, x in prose_findings(man, lambda n: line, claims, inherited(e, by_id))]
        if isinstance(note, str):
            out += [("V1", man, manifest_line(e["id"], "evidence", root, man), f"entry {e['id']}: {x}") for _, x in evidence.check(note, logs_root, logs)]
        if not route_files(e):
            continue
        frames = e.get("frames") if isinstance(e.get("frames"), int) else None
        played = [(p, line, f) for f in route_files(e) for p, line in press_passes(texts.get(f, "")) if frames is None or p <= frames]
        checks = [c.get("pass", 0) for c in e.get("checks") or [] if isinstance(c, dict)]
        if not checks:
            out.append(("E1", man, 1, f"entry {e['id']} has press files and no check: add one at its end"
                        + (f" (pass {max(played)[0]} or later)" if played else "")))
        elif played and max(checks) < max(played)[0] - END_SLACK:
            top, line, f = max(played)
            out.append(("E1", f, line, f"entry {e['id']}: its last check is at pass {max(checks)}, its last press at pass {top}: nothing checks the "
                        f"route's end (add a check at pass {top} or later)"))
    for d in docs:
        try:
            text = (rev_blob(root, docs_rev, d) if docs_rev else inside(root, d).read_bytes()).decode("utf-8")
        except (OSError, UnicodeDecodeError) as err:
            out.append(("V1", d, 1, f"cannot read the changed document ({unreadable(err)}): its evidence claims are unchecked"))
            continue
        out += [("V1", d, n, x) for n, x in evidence.check(text, logs_root, logs)]
    return out


def inside(root, f):
    """root / f, or an OSError when it resolves outside root (an absolute or `..` name, a symlink to elsewhere): the lint reads the
    tree's bytes only, never a file that can change apart from the commit (m7-retrolint4fix2 review, finding 4)."""
    full = Path(root) / f
    if not full.resolve().is_relative_to(Path(root).resolve()):
        raise OSError(f"{f} resolves outside the tree, to {full.resolve()}")
    return full


def rev_blob(root, rev, f):
    """The bytes of `f` at commit `rev` (`git cat-file`), or an OSError: a symlink there is never followed, like `inside()`."""
    r = subprocess.run(["git", "ls-tree", "-z", rev, "--", f], cwd=root, capture_output=True)
    try:
        entries = gitrec.tree_entries(r.stdout)
    except gitrec.GitRecordError as e:
        raise OSError(f"{f} in {rev}: {e}") from e
    if r.returncode != 0 or not entries:
        raise OSError(f"{f} is not in {rev}")
    mode, _kind, blob, _path = entries[0]
    if mode not in ("100644", "100755"):
        raise OSError(f"{f} is not a regular file in {rev} (mode {mode})")
    return subprocess.run(["git", "cat-file", "blob", blob], cwd=root, capture_output=True, check=True).stdout


def docs_revision(root, head):
    """The commit [V1] reads the range's changed docs from: --range's HEAD when it is not the checked-out commit (a reviewer
    linting a branch tip from another checkout, design2skip1 review #5), else None (the checkout, which [R2] holds to the tip)."""
    if not head:
        return None
    h = subprocess.run(["git", "rev-parse", "--verify", "--quiet", head + "^{commit}"], cwd=root, capture_output=True, text=True).stdout.strip()
    return h if h and h != git(root, "rev-parse", "HEAD").strip() else None


def unreadable(err):
    """The reason a file could not be read: an OS error, or bytes that are not UTF-8."""
    if isinstance(err, UnicodeDecodeError):
        return f"not UTF-8: {err.reason} at byte {err.start}"
    return err.strerror or str(err)


def git(root, *args):
    r = subprocess.run(["git", *args], cwd=root, capture_output=True)
    if r.returncode != 0:
        raise SystemExit(f"routelint: git {' '.join(args)}: {r.stderr.decode(errors='replace').strip()}")
    try:
        return r.stdout.decode("utf-8")
    except UnicodeDecodeError as e:
        raise SystemExit(f"routelint: git {' '.join(args)}: output not UTF-8 ({e.reason} at byte {e.start})")


def names(root, *args):
    """The paths a `git diff`/`diff-tree` lists, NUL-delimited (`-z`): a name with a space, a quote or non-ASCII bytes is one
    unquoted path, never split or left in Git's C quoting (m7-retrolint4fix2 review, finding 3)."""
    return [n for n in git(root, *args[:1], "-z", *args[1:]).split("\0") if n]


def changed_ids(entries, root, base, head, manifest=MANIFEST, ids=None):
    """The ids whose manifest entry or press files differ between BASE and HEAD (None: the working tree). `manifest`: the file the
    entries come from; `ids`: only these entries come from it (--charged: the overlay's; an overlay new since BASE reads as empty)."""
    names_ = set(names(root, "diff", "--name-only", base, *([head] if head else [])))
    old = None
    if manifest in names_:
        exists = subprocess.run(["git", "cat-file", "-e", f"{base}:{manifest}"], cwd=root, capture_output=True).returncode == 0
        old = {e["id"]: e for e in ((yaml.safe_load(git(root, "show", f"{base}:{manifest}")) if exists else None) or {}).get("milestones", [])}
    return {e["id"] for e in entries if route_files(e) and (ids is None or e["id"] in ids)
            and (set(route_files(e)) & names_ or (old is not None and old.get(e["id"]) != e))}


RANGE_RE = re.compile(r"([0-9A-Za-z_./^~-]+)\.\.([0-9A-Za-z_./^~-]+)")


def report_range(text):
    """The (BASE, TIP) of a report's first line that says "review range" and holds `A..B`, else None."""
    for line in text.splitlines():
        if re.search(r"review range", line, re.I):
            m = RANGE_RE.search(line.replace("`", " "))
            if m:
                return m.group(1), m.group(2).rstrip(".")      # a sentence's full stop is not part of the revision
    return None


def range_check(root, report, base, head):
    """-> ([(rule, file, line, text)], [notes]): [R1] when --range BASE [HEAD] is narrower than the report's review range."""
    try:
        got = report_range(Path(report).read_bytes().decode("utf-8"))
    except (OSError, UnicodeDecodeError) as e:
        return [("R1", report, 1, f"cannot read the report ({unreadable(e)}): [R1] not checked")], []
    if not got:
        return [], [f"{report} names no review range (`BASE..TIP` on a line that says \"review range\"); [R1] not checked"]

    def rev(r):
        p = subprocess.run(["git", "rev-parse", "--verify", "--quiet", r + "^{commit}"], cwd=root, capture_output=True, text=True)
        return p.stdout.strip() if p.returncode == 0 else None

    def ancestor(a, b):
        return gitrec.known_ancestor(root, a, b, "routelint")
    rbase, rtip, lbase = rev(got[0]), rev(got[1]), rev(base)
    lhead = rev(head) if head else None
    if None in (rbase, rtip, lbase) or (head and not lhead):
        return [], [f"git cannot resolve {got[0]}..{got[1]} (the report) or {base}{'..' + head if head else ''} (--range); [R1] not checked"]
    found, line = [], next(i for i, x in enumerate(Path(report).read_bytes().decode("utf-8").splitlines(), 1) if re.search(r"review range", x, re.I))
    if lbase != rbase and ancestor(rbase, lbase):
        found.append(("R1", report, line, f"--range starts at {base}, after the review range's BASE {got[0]}: run `--range {got[0]} {head or got[1]}`"))
    if lhead and not ancestor(rtip, lhead):
        found.append(("R1", report, line, f"--range stops at {head}, before the review range's tip {got[1]}: run `--range {base} {got[1]}`"))
    return found, []


def range_docs(root, base, head):
    """The docs (`docs/**`) the range changed and did not delete (`--diff-filter=d`: the revision tree decides, not the disk): [V1]
    reads their evidence lines, and one it cannot read is a finding, never dropped."""
    return [n for n in names(root, "diff", "--name-only", "--diff-filter=d", base, *([head] if head else [])) if n.startswith("docs/")]


def owners(root, base, head, entries):
    """(files, entry ids) the range's own commits changed (first parent, no merge): anything else in a finding came in by a merge."""
    rng = f"{base}..{head or 'HEAD'}"
    files, ids = set(), set()
    for c in git(root, "log", "--first-parent", "--no-merges", "--format=%H", rng).split():
        changed = names(root, "diff-tree", "--no-commit-id", "--name-only", "-r", c)
        files |= set(changed)
        if MANIFEST in changed:
            def load(r):
                try:
                    return {e["id"]: e for e in (yaml.safe_load(git(root, "show", f"{r}:{MANIFEST}")) or {}).get("milestones", [])}
                except SystemExit:
                    return {}
            old, new = load(c + "^"), load(c)
            ids |= {i for i in set(old) | set(new) if old.get(i) != new.get(i)}
    return files, ids


def merge_of(root, base, head, path):
    """The first-parent merge of the range that brought `path` in (short sha), else None."""
    out = git(root, "log", "--first-parent", "--merges", "--format=%h %s", f"{base}..{head or 'HEAD'}", "--", path).splitlines()
    return out[-1] if out else None


def tag_imported(found, root, base, head, own):
    """Each finding outside the range's own work gets its merge and owner named."""
    files, ids = own
    out = []
    for rule, f, n, text in found:
        m = re.match(r"entry (\S+?):", text)
        mine = (m.group(1) in ids) if (f == MANIFEST and m) else (f in files)
        if not mine and rule not in ("R1", "R2"):
            got = merge_of(root, base, head, f)
            if got:
                sha, _, subject = got.partition(" ")
                text += f" (imported via merge {sha} \"{subject[:60]}\": account for it in the report; its owner is the branch that merge brought in)"
        out.append((rule, f, n, text))
    return out


def tip_check(root, report, files, head):
    """[R2]: the linted files are committed, and --range's HEAD is the checked-out HEAD."""
    out = []
    dirty = [x[3:] for x in git(root, "status", "--porcelain", "--", *sorted(files)).splitlines() if x.strip()] if files else []
    if dirty:
        out.append(("R2", report, 1, f"the lint read uncommitted changes ({', '.join(dirty[:4])}{', ...' if len(dirty) > 4 else ''}): "
                    "commit, then lint the committed tip"))
    if head:
        h = subprocess.run(["git", "rev-parse", "--verify", "--quiet", head + "^{commit}"], cwd=root, capture_output=True, text=True).stdout.strip()
        if h and h != git(root, "rev-parse", "HEAD").strip():
            out.append(("R2", report, 1, f"--range stops at {head}, but the lint reads the checked-out tree at HEAD "
                        f"{git(root, 'rev-parse', '--short', 'HEAD').strip()}: check out {head} or give HEAD"))
    return out


HOST_ONLY = "host evidence outside this MJS job's tree, unchecked, not a pass"


def split_host_evidence(found, logs_root):
    """(findings, unchecked): a [V1] finding that says only that an absolute host log is not there, in an MJS job whose tree
    cannot hold it (evidence.host_only(): another worktree's build/, a host folder), moves to the unchecked notes, the way
    tools/mjs/reportlint_job.py lists such logs as `unchecked_evidence` (m7-toolcarry8). On the host, and for a log the job
    can read, every finding stays."""
    keep, unchecked = [], []
    for x in found:
        (unchecked if x[0] == "V1" and evidence.unreachable(x[3], logs_root) else keep).append(x)
    return keep, unchecked


def main(argv=None, root=ROOT, logs_root=None):
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0], epilog=ADVISORY)
    g = ap.add_mutually_exclusive_group(required=True)
    g.add_argument("--range", nargs="+", metavar=("BASE", "HEAD"))
    g.add_argument("--all", action="store_true")
    g.add_argument("--entry", action="append", metavar="ID")
    ap.add_argument("--fix", action="store_true", help="write the [F1] header lines")
    ap.add_argument("--report", metavar="FILE", help="with --range: [R1], the range must cover the report's review range")
    ap.add_argument("--charged", action="store_true", help=f"lint the manifest with {CHARGED}'s entries in place of the same ids "
                    "(the stage set-up charge's routes, which the default release check runs since 2026-12-01, m7-cdcharge5)")
    a = ap.parse_args(argv)
    print(f"routelint: {ADVISORY}")
    root = Path(root)
    try:
        if a.range and len(a.range) > 2:
            raise ValueError("--range takes BASE and at most HEAD")
        if a.report and not a.range:
            raise ValueError("--report goes with --range")
        text = (root / MANIFEST).read_text(encoding="utf-8")       # the checked-out tree is what is linted; --range only chooses the entries
        entries = (yaml.safe_load(text) or {}).get("milestones")
        if not isinstance(entries, list) or not all(isinstance(e, dict) and "id" in e for e in entries):
            raise ValueError(f"{MANIFEST}: no `milestones` list of entries with ids")
        where = {}
        if a.charged:
            over = (yaml.safe_load((root / CHARGED).read_text(encoding="utf-8")) or {}).get("milestones")
            if not isinstance(over, list) or not all(isinstance(e, dict) and "id" in e for e in over):
                raise ValueError(f"{CHARGED}: no `milestones` list of entries with ids")
            by = {e["id"]: e for e in over}
            if len(by) != len(over) or set(by) - {e["id"] for e in entries}:
                raise ValueError(f"{CHARGED}: an id repeated or not in {MANIFEST}")
            entries = [by.get(e["id"], e) for e in entries]
            where = dict.fromkeys(by, CHARGED)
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
        chosen = changed_ids(entries, root, a.range[0], a.range[1] if len(a.range) == 2 else None, ids={e["id"] for e in entries} - set(where) if where else None)
        if where:
            chosen |= changed_ids(entries, root, a.range[0], a.range[1] if len(a.range) == 2 else None, CHARGED, set(where))
    head = a.range[1] if a.range and len(a.range) == 2 else None
    docs = range_docs(root, a.range[0], head) if a.range else []
    found = lint(entries, chosen, root, a.fix, docs, logs_root, where, docs_revision(root, head) if a.range else None)
    found, unchecked = split_host_evidence(found, root if logs_root is None else logs_root)
    if a.range:
        found = tag_imported(found, root, a.range[0], head, owners(root, a.range[0], head, entries))
    if a.report:
        more, notes = range_check(root, a.report, a.range[0], head)
        found += more
        linted = {MANIFEST, *([CHARGED] if a.charged else []), *docs, *(f for e in entries if e["id"] in chosen for f in route_files(e))}
        found += tip_check(root, a.report, linted, head)
        for n in notes:
            print(f"routelint: note: {n}")
    for rule, f, line, text in found:
        print(f"routelint: [{rule}] {f}:{line}: {text}")
    for rule, f, line, text in unchecked:
        print(f"routelint: unchecked [{rule}] {f}:{line}: {text}; {HOST_ONLY}")
    n = sum(1 for e in entries if e["id"] in chosen)
    print(f"routelint: {len(found)} finding{'s' if len(found) != 1 else ''} in {n} entr{'ies' if n != 1 else 'y'}"
          + (" (after --fix)" if a.fix else "") + (f", {len(unchecked)} unchecked (not a pass)" if unchecked else ""))
    return 1 if found else 0


if __name__ == "__main__":
    sys.exit(main())
