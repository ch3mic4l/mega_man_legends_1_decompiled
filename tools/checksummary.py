#!/usr/bin/env python3
"""Check summaries from retained run records (retro 2026-11-24 #2): one canonical result line per required check, read from the
run outputs a task keeps, so a report pastes results instead of retyping them.

  .venv/bin/python tools/checksummary.py run --task ID --check NAME [--label base|tip] [--tree DIR] -- COMMAND ARGS...
  .venv/bin/python tools/checksummary.py summary --task ID [--tree DIR] [--brief BRIEF] [--report REPORT] [--range BASE..TIP]

`run` runs COMMAND in the tree (stdout and stderr together, in order) and retains its output as `.team/<task>-<check>[-<label>].txt`
under a record header: the check, label, command, cwd, the revision it checked (`--head SHA` in the command, else HEAD), the range
(`--range A [B]` or a positional `A..B` in the command, B defaulting to that revision), the lane refs (master and every branch a
worktree has checked out, read when the run starts), the uncommitted file count (untracked files too; `.team/` is ignored), the exit status and the seconds. It prints the canonical line and exits with
the command's status. A second run of the same check and label replaces the file (the file is always one run).

`summary` reads every retained output of the task: `.team/<task>-*.txt|log|out` in the tree, plus each `.team/...` file the report
names. A recorded output gives every field from its header; an older file without one gives what its text and name hold (the
tool's summary line, a sha in the file name, a namepreflight heading's range, a `lane refs:` line) and prints the rest as
`unrecorded`, never a guess. The required checks are the brief's `Checks:` and `Also:` commands (backticked, and the bare lint
names), plus reportlint (the report's own last check); without a brief, the retained outputs alone. A required check with no
retained output is printed as MISSING. Each line:

  - KIND: `<the tool's summary line>`[ at BASE|at tip] (exit N; `COMMAND`; range A..B at REV; lane refs: L1 SHA, ...; output `PATH`)

Last line `checksummary: N required check(s): M retained, K missing; R output(s) read`. Exit 0 when nothing required is missing,
1 when something is, 2 usage. tools/reportlint.py reads the same records ([K1]-[K3]: lane refs of one run, BASE and tip counts,
a stated count or exit status against its retained output). Tests: tests/test_checksummary.py.
"""
import argparse
import os
import re
import shlex
import subprocess
import sys
import time
from pathlib import Path

HEADER = "# checksummary: record v1"
HEADER_END = "# ---"
FIELD_RE = re.compile(r"^# ([a-z ]+): ?(.*)$")
SHA_RE = re.compile(r"(?<![0-9a-f])[0-9a-f]{7,40}(?![0-9a-f])")
LANE_PAIR_RE = re.compile(r"([A-Za-z][\w.-]*)\s+([0-9a-f]{7,40})\b")
UNRECORDED = "unrecorded"

# (kind, summary-line pattern, count group): the tool's own last line. The first integer the group holds is the count.
SUMMARY_PATTERNS = [
    ("fakematch", re.compile(r"^fakematch --check: (\d+) finding\(s\)"), 1),
    ("formlint", re.compile(r"^formlint: (\d+) functions? in the range: \w+"), 1),
    ("devicelint", re.compile(r"^devicelint --(?:range|tree): (\d+) finding\(s\)"), 1),
    ("extentlint", re.compile(r"^extentlint --(?:range|tree): (\d+) hit\(s\)"), 1),
    ("xdeclcheck", re.compile(r"^xdeclcheck --\w+: .*?(\d+) mismatch\(es\)"), 1),
    ("tablecheck", re.compile(r"^tablecheck: (?:(?:\d+) unit\(s\), \d+ C functions in tables or records, (\d+) mismatch\(es\)|.*: clean$)"), 1),
    # the count is the renames; a LIVE or UNRELEASED line counts claim rows instead, so it gives no count (its line is quoted whole)
    ("namepreflight --evidence", re.compile(r"^namepreflight: (?:OK evidence \((\d+) rename\(s\)|LIVE \d+ claim row\(s\))"), 1),
    ("namepreflight", re.compile(r"^namepreflight: (?:OK \((\d+) rename\(s\)|UNRELEASED \d+ claim row\(s\))"), 1),
    ("reportlint", re.compile(r"^reportlint: (?:pre-review: (\d+) not accounted for|(\d+) findings?$)"), 1),
    ("claimslint", re.compile(r"^claimslint: .*?(\d+) row\(s\)"), 1),
    ("branchclash", re.compile(r"^branchclash: (?:OK \((\d+) file\(s\)|CONFLICT)"), 1),
    ("make check", re.compile(r"^make check: all (\d+) files byte-identical"), 1),
    ("make pc-check", re.compile(r"^pc-check: (?:(\d+) files compile clean|lint only|FAIL)"), 1),
    ("farm", re.compile(r"pc-functest FARM(?: QUICK)?: (?:PASS|FAIL) \((\d+) checks"), 1),
    ("make mergetests-range", re.compile(r"^mergetests: (\d+) test files passed"), 1),
    ("pytest", re.compile(r"^=*\s*(?:\d+ failed, )?(\d+) passed\b"), 1),
]
KNOWN_LINTS = ("formlint", "devicelint", "extentlint", "xdeclcheck", "tablecheck", "claimslint", "branchclash", "fakematch")


def git(tree, *args):
    try:
        r = subprocess.run(["git", *args], cwd=tree, capture_output=True, text=True, timeout=60)
    except (OSError, subprocess.TimeoutExpired):
        return None
    return r.stdout.strip() if r.returncode == 0 else None


def resolve(tree, rev):
    """The full sha of REV in TREE, or None."""
    return git(tree, "rev-parse", "--verify", "--quiet", f"{rev}^{{commit}}") if tree and rev else None


def task_stem(task):
    """`mml-m7-x-r1` (the Servbot id) and `m7-x-r1` name the same files: `.team/m7-x-r1-*`."""
    return task[4:] if task.startswith("mml-") else task


def farm_command(text):
    """True when TEXT runs the farm test (`make pc-test-farm`, `make pc-san-test-farm`): its check is `farm`, in a brief's
    `Checks:` line and in a recorded run alike (m7-retrotool2fix r1, retrotool2 review P2 #2)."""
    return "pc-test-farm" in text or "pc-san-test-farm" in text


def kind_of_command(cmd):
    """The check a command line runs, by the same name the brief and the retained output use: `make check`, `git diff --check`,
    `formlint`, `namepreflight --evidence`, `pytest test_a test_b`, ...; None for an empty command."""
    words = [w for w in (shlex.split(cmd) if isinstance(cmd, str) else list(cmd))
             if w not in ("nice", "env", "-m", "-q", "python3", "python") and not w.endswith("/python")]
    words = [w for w in words if not re.fullmatch(r"[A-Z_]+=\S*", w)]
    if not words:
        return None
    if words[0] == "make" and len(words) > 1:
        return "farm" if farm_command(words[1]) else f"make {words[1]}"
    if words[0] == "git" and len(words) > 1:
        return "git diff --check" if words[1] == "diff" and "--check" in words else f"git {words[1]}"
    if words[0] == "pytest" or words[0].endswith("/pytest"):
        tests = [Path(w).stem for w in words[1:] if w.endswith(".py")]
        return "pytest" + ("".join(f" {t}" for t in tests))
    stem = Path(words[0]).stem
    if stem == "namepreflight":
        for flag in ("--evidence", "--skipped"):
            if flag in words:
                return f"namepreflight {flag}"
    if stem == "pc_check":
        return "make pc-check"
    if stem in ("functest_farm",):
        return "farm"
    if stem == "mergetests":
        return "make mergetests-range"           # the target runs tools/orch/mergetests.py: one check
    return stem


def brief_required(brief_text):
    """[(kind, as the brief writes it)] for the brief's `Checks:` and `Also:` lines: each backticked command, and each bare lint
    name outside backticks; reportlint is always required (the report's last check)."""
    out = []
    for line in (brief_text or "").splitlines():
        if not re.match(r"\W*(Checks|Also):", line):
            continue
        for cmd in re.findall(r"`([^`]+)`", line):
            if re.match(r"\s*Tested:", cmd):
                k = "farm"                     # the brief's `Tested: <sha> (group <id>, PASS ...)` form: the farm's own line
            elif re.fullmatch(r"\s*tests/\S+\.py\s*", cmd):
                k = f"pytest {Path(cmd.strip()).stem}"
            elif farm_command(cmd):
                k = "farm"
            else:
                try:
                    k = kind_of_command(cmd)
                except ValueError:
                    continue
            if k and not re.fullmatch(r"[A-Z_]+|\.\.\.", k):
                out.append((k, cmd))
        bare = re.sub(r"`[^`]*`", " ", line)
        for name in KNOWN_LINTS:
            if re.search(rf"(?<![\w/.-]){name}(?![\w-])", bare):
                out.append((name, name))
    if not any(k == "reportlint" for k, _ in out):
        out.append(("reportlint", "tools/reportlint.py REPORT --brief BRIEF"))
    seen, uniq = set(), []
    for k, c in out:
        if k not in seen:
            seen.add(k)
            uniq.append((k, c))
    return uniq


def read_header(text):
    """({field: value}, body) of a recorded output; ({}, text) for a file without the record header."""
    lines = text.splitlines()
    if not lines or lines[0].strip() != HEADER:
        return {}, text
    fields = {}
    for i, x in enumerate(lines[1:], 1):
        if x.strip() == HEADER_END:
            return fields, "\n".join(lines[i + 1:])
        m = FIELD_RE.match(x)
        if m:
            fields[m.group(1)] = m.group(2).strip()
    return fields, ""


def kind_matches(k, kind):
    """True when the summary line kind K is the check KIND (`pytest` stands for every `pytest FILE ...` check)."""
    return k == kind or k == "pytest" and kind.startswith("pytest")


def summary_lines(body, kind=None, spans=False):
    """[(kind, the tool's summary line, its count or None)] of BODY, every one of them in order; only KIND's when given. With
    SPANS, each backticked span of a line is read as a line too (a report that quotes the tool's line inside prose)."""
    out = []
    for x in body.splitlines():
        cands = [x.strip()] + ([y.strip() for y in re.findall(r"`([^`\n]+)`", x)] if spans else [])
        for s in cands:
            hit = next(((k, pat.search(s)) for k, pat, _g in SUMMARY_PATTERNS if (not kind or kind_matches(k, kind))
                        and pat.search(s)), None)
            if hit:
                m = hit[1]
                out.append((hit[0], s, next((int(v) for v in m.groups() if v is not None), None)))
                break
    return out


def lane_refs_of(text):
    """{branch: sha} named on the text's `lane refs:` lines (a record header's, or a line the output itself holds)."""
    out = {}
    for x in text.splitlines():
        m = re.search(r"lane refs?\s*:\s*(.*)$", x, re.I)
        if m:
            for b, s in LANE_PAIR_RE.findall(m.group(1)):
                out.setdefault(b, s)
    return out


def parse_output(path, text, tree=None, rng=None):
    """Every field one retained output gives, from the same run: {path, kind, label, command, exit, rev, range, lane_refs, line,
    count, recorded, runs, notes}. A field the file does not record is None (printed `unrecorded`)."""
    fields, body = read_header(text)
    name = Path(path).name
    kind = fields.get("check") or None
    found = summary_lines(body, None)
    if kind:
        own = [f for f in found if kind_matches(f[0], kind)]
    else:
        own = found
        kinds = {f[0] for f in found}
        kind = found[-1][0] if len(kinds) == 1 else (sorted(kinds)[0] if kinds else None)
        own = [f for f in found if f[0] == kind]
    if kind == "namepreflight" and re.search(r"^## namepreflight \S+ \(lane [^)]*\) -- advisory evidence", body, re.M):
        kind = "namepreflight --evidence"
    if fields.get("command") and not fields.get("check"):
        kind = kind_of_command(fields["command"]) or kind
    notes = []
    distinct = list(dict.fromkeys(line for _k, line, _n in own))
    if len(distinct) > 1:
        notes.append(f"{len(distinct)} different summary lines in one file (two runs?): {' | '.join(distinct)}")
    line, count = (own[-1][1], own[-1][2]) if own else (None, None)
    # a recorded check with no summary line of its own (`make hygiene`, whose steps print theirs): its last output line, quoted as
    # such, never a count
    last = None
    if not own and fields:
        last = next((x.strip() for x in reversed(body.splitlines()) if x.strip()), None)
    rev = fields.get("rev") or None
    rev_from = "record" if rev else None
    nrange = None
    m = re.search(r"^## namepreflight (\S+?)\.\.(\S+?) \(lane", body, re.M)
    if m:
        nrange = (m.group(1), m.group(2))
    if not rev:
        for s in SHA_RE.findall(name):
            if resolve(tree, s) or not tree:
                rev, rev_from = s, "file name"
                break
    if not rev and kind == "farm" and line:
        fm = re.search(r"\brev ([0-9a-f]{7,40})", line)
        if fm:
            rev, rev_from = fm.group(1), "farm line"
    if not rev and nrange:
        rev, rev_from = nrange[1], "namepreflight heading"
    rec_range = fields.get("range") or None
    span = tuple(rec_range.split("..", 1)) if rec_range and ".." in rec_range else nrange
    label = (fields.get("label") or "").lower() or None
    label_from = "record" if label else None
    if not label:
        label = label_of(name, rev, rng, tree)
        label_from = None if not label else "revision" if rev and rng and (same(tree, rev, rng[0]) or same(tree, rev, rng[1])) \
            else "file name"
    exit_status = fields.get("exit")
    refs = lane_refs_of("lane refs: " + fields["lane refs"]) if fields.get("lane refs") else lane_refs_of(body)
    return {
        "path": str(path), "kind": kind, "label": label, "label_from": label_from, "command": fields.get("command") or None,
        "exit": int(exit_status) if exit_status and re.fullmatch(r"-?\d+", exit_status) else None,
        "rev": rev, "rev_from": rev_from, "range": span, "lane_refs": refs or None, "line": line, "count": count,
        "recorded": bool(fields), "dirty": fields.get("dirty"), "notes": notes, "empty": not body.strip(), "last": last,
    }


def same(tree, a, b):
    if not a or not b:
        return False
    ra, rb = resolve(tree, a), resolve(tree, b)
    if ra and rb:
        return ra == rb
    a, b = a.lower(), b.lower()
    return len(min(a, b, key=len)) >= 7 and (a.startswith(b) or b.startswith(a))


def label_of(name, rev, rng, tree):
    """`base` or `tip` for an output: the revision it checked against the review range's ends, else the one run word its file name
    holds (`-base`, `-tip`; `head` is the tip only when the name holds no sha); None when neither decides."""
    if rev and rng:
        if same(tree, rev, rng[0]):
            return "base"
        if same(tree, rev, rng[1]):
            return "tip"
    words = {w.lower() for w in re.findall(r"(?<![a-z])(tip|head|base)(?![a-z])", name, re.I)}
    if "head" in words and SHA_RE.search(name):
        words.discard("head")
    runs = {"tip" if w in ("tip", "head") else "base" for w in words}
    return runs.pop() if len(runs) == 1 else None


def retained_files(tree, task, report_text=None):
    """The task's retained outputs: `.team/<task>-*.txt|log|out` in the tree (not its brief, report or review) and every `.team/`
    file the report names."""
    stem = task_stem(task)
    team = Path(tree) / ".team"
    out = []
    if team.is_dir():
        for p in sorted(team.iterdir()):
            if p.name.startswith(stem + "-") and p.suffix in (".txt", ".log", ".out") and p.is_file():
                out.append(p)
    for m in re.finditer(r"(?<![\w/.-])((?:~|/)?[\w./~-]*\.team/[\w./-]+\.(?:txt|log|out))", report_text or ""):
        p = m.group(1).rstrip(".")
        q = Path(p).expanduser() if p.startswith(("/", "~")) else Path(tree) / p
        if q.is_file() and q.resolve() not in {x.resolve() for x in out}:
            out.append(q)
    return out


def rel(tree, p):
    try:
        return str(Path(p).resolve().relative_to(Path(tree).resolve()))
    except ValueError:
        return str(p)


def canonical(o, tree):
    """One canonical result line for the parsed output O."""
    show = lambda v: v if v is not None else UNRECORDED
    result = f"`{o['line']}`" if o["line"] else "no output" if o.get("empty") else \
        f"no summary line; its last line `{o['last'][:160]}`" if o.get("last") else "no summary line in the output"
    lab = {"base": " at BASE", "tip": " at tip"}.get(o["label"], "")
    if lab and o.get("label_from") == "file name":
        lab += " (by its file name)"
    span = f"{o['range'][0][:10]}..{o['range'][1][:10]}" if o["range"] else UNRECORDED
    at = f"{o['rev'][:10]}" + (f" ({o['rev_from']})" if o["rev_from"] not in (None, "record") else "") if o["rev"] else UNRECORDED
    refs = ", ".join(f"{b} {s[:10]}" for b, s in sorted(o["lane_refs"].items())) if o["lane_refs"] else UNRECORDED
    cmd = f"`{o['command']}`" if o["command"] else f"command {UNRECORDED}"
    extra = "".join(f"; NOTE: {n}" for n in o["notes"])
    if o.get("dirty") not in (None, "0"):
        extra += f"; NOTE: {o['dirty']} uncommitted file(s) when it ran"
    return (f"- {o['kind'] or 'unknown'}: {result}{lab} (exit {show(o['exit'])}; {cmd}; range {span} at {at}; "
            f"lane refs: {refs}; output `{rel(tree, o['path'])}`{extra})")


def lane_refs_now(tree):
    """`branch sha10, ...` for master and every branch a worktree of the repo has checked out (the open lanes), read now."""
    wt = git(tree, "worktree", "list", "--porcelain") or ""
    names = ["master"] + [b for b in re.findall(r"^branch refs/heads/(\S+)$", wt, re.M) if b != "master"]
    out = []
    for b in dict.fromkeys(names):
        sha = git(tree, "rev-parse", "--verify", "--quiet", f"refs/heads/{b}")
        if sha:
            out.append(f"{b} {sha[:10]}")
    return ", ".join(out)


def command_range(tree, words, rev):
    """(BASE, TIP) a command line runs on: `--range A [B]`, `--range=A`, or a positional `A..B`; TIP defaults to REV."""
    for i, w in enumerate(words):
        if w == "--range" and i + 1 < len(words):
            nxt = words[i + 2] if i + 2 < len(words) and not words[i + 2].startswith("-") else None
            return words[i + 1], nxt or rev
        if w.startswith("--range="):
            return w.split("=", 1)[1], rev
    for w in words:
        if re.fullmatch(r"[\w./^~-]+\.\.[\w./^~-]+", w) and not w.startswith("."):
            a, b = w.split("..", 1)
            return a, b
    if words[:2] == ["git", "diff"]:                  # `git diff --check A [B]`: A..B, B defaulting to the worktree's REV
        revs = [w for w in words[2:] if not w.startswith("-")]
        if revs:
            return revs[0], revs[1] if len(revs) > 1 else rev
    return None


def cmd_run(a):
    tree = Path(a.tree).resolve()
    words = a.command[1:] if a.command and a.command[0] == "--" else a.command
    if not words:
        print("checksummary: run: no command after --", file=sys.stderr)
        return 2
    check = a.check or kind_of_command(words)
    head = git(tree, "rev-parse", "HEAD")
    rev = head
    if "--head" in words and words.index("--head") + 1 < len(words):
        rev = resolve(tree, words[words.index("--head") + 1]) or words[words.index("--head") + 1]
    span = command_range(tree, words, rev)
    if span:
        span = tuple(resolve(tree, x) or x for x in span)
    refs = lane_refs_now(tree)
    dirty = len([x for x in (git(tree, "status", "--porcelain") or "").splitlines() if x.strip()])
    t0 = time.time()
    try:
        r = subprocess.run(words, cwd=tree, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, stdin=subprocess.DEVNULL)
        output, status = r.stdout.decode("utf-8", errors="replace"), r.returncode
    except OSError as e:
        output, status = f"checksummary: cannot run {words[0]}: {e}\n", 127
    secs = time.time() - t0
    label = f"-{a.label}" if a.label else ""
    out = tree / ".team" / f"{task_stem(a.task)}-{re.sub(r'[^A-Za-z0-9]+', '-', check).strip('-')}{label}.txt"
    out.parent.mkdir(exist_ok=True)
    head_lines = [HEADER, f"# check: {check}", f"# label: {a.label or ''}", f"# command: {shlex.join(words)}", f"# cwd: {tree}",
                  f"# head: {head or ''}", f"# rev: {rev or ''}", f"# range: {'..'.join(span) if span else ''}",
                  f"# lane refs: {refs}", f"# dirty: {dirty}", f"# exit: {status}", f"# seconds: {secs:.1f}", HEADER_END]
    tmp = out.with_suffix(".tmp")
    tmp.write_text("\n".join(head_lines) + "\n" + output)
    os.replace(tmp, out)
    o = parse_output(out, out.read_text(errors="replace"), tree, span)
    print(canonical(o, tree))
    return status


def covers(kind, okind):
    """True when an output of check OKIND answers the required check KIND: the same check, or a pytest run whose test files
    include every file KIND names (one run of three test files answers `pytest test_a`)."""
    if kind == okind:
        return True
    if kind.startswith("pytest") and (okind or "").split()[:1] == ["pytest"]:
        return set(kind.split()[1:]) <= set(okind.split()[1:])
    return False


def find_brief(tree, task):
    stem = task_stem(task)
    common = git(tree, "rev-parse", "--path-format=absolute", "--git-common-dir")
    roots = [Path(tree)] + ([Path(common).parent] if common else [])
    for r in roots:
        p = r / ".team" / f"{stem}-task.md"
        if p.is_file():
            return p
    return None


def cmd_summary(a):
    tree = Path(a.tree).resolve()
    stem = task_stem(a.task)
    report = Path(a.report) if a.report else tree / ".team" / f"{stem}-report.md"
    report_text = report.read_text(errors="replace") if report.is_file() else ""
    brief = Path(a.brief) if a.brief else find_brief(tree, a.task)
    brief_text = brief.read_text(errors="replace") if brief and brief.is_file() else None
    rng = None
    if a.range:
        if ".." not in a.range:
            print("checksummary: --range wants BASE..TIP", file=sys.stderr)
            return 2
        rng = tuple(a.range.split("..", 1))
    elif report_text:
        m = re.search(r"review range[^\n]*?`?([0-9A-Za-z_./^~-]+)\.\.([0-9A-Za-z_./^~-]+?)`?(?=[\s.,;)`]|$)", report_text, re.I)
        if m:
            rng = (m.group(1), m.group(2))
    files = retained_files(tree, a.task, report_text)
    outs = [parse_output(p, p.read_text(errors="replace"), tree, rng) for p in files]
    outs = [o for o in outs if o["kind"]]
    required = brief_required(brief_text) if brief_text is not None else []
    print(f"checksummary: {stem} in {tree} (HEAD {(git(tree, 'rev-parse', 'HEAD') or '?')[:10]}); review range "
          f"{'..'.join(x[:10] for x in rng) if rng else 'not given'}; brief {brief or 'none'}")
    missing, shown = 0, set()
    for kind, as_written in required:
        mine = [o for o in outs if covers(kind, o["kind"])]
        if not mine:
            missing += 1
            pasted = [i for i, x in enumerate(report_text.splitlines(), 1) if summary_lines(x, kind, spans=True)]
            where = (f"; the report pastes the tool's line at {report.name}:{','.join(map(str, pasted[:4]))}, which no retained "
                     "output backs") if pasted else ""
            print(f"- {kind}: MISSING (no retained output of this task: `.team/{stem}-*`; the brief writes `{as_written}`{where}; "
                  f"retain it with `tools/checksummary.py run --task {stem} --check '{kind}' -- COMMAND`)")
            continue
        for o in mine:
            if o["path"] not in shown:          # one pytest run answers several required test files: printed once
                shown.add(o["path"])
                print(canonical(o, tree))
    for o in outs:
        if o["path"] not in shown:
            own = Path(o["path"]).name.startswith(stem + "-")
            print(canonical(o, tree) + ("" if own else " (another task's output, named in the report)")
                  + ("" if brief_text is None else " (not a check the brief names)"))
    if not outs and brief_text is None:
        print(f"- no retained output of this task (`.team/{stem}-*`) and no brief: nothing to summarize")
    print(f"checksummary: {len(required)} required check(s): {len(required) - missing} retained, {missing} missing; "
          f"{len(outs)} output(s) read")
    return 1 if missing or (brief_text is None and not outs) else 0


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.split("\n\n")[0], formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = ap.add_subparsers(dest="mode", required=True)
    r = sub.add_parser("run", help="run a check and retain its output under a record header")
    r.add_argument("--task", required=True)
    r.add_argument("--check", help="the check's name (default: from the command)")
    r.add_argument("--label", choices=("base", "tip"))
    r.add_argument("--tree", default=".")
    r.add_argument("command", nargs=argparse.REMAINDER)
    s = sub.add_parser("summary", help="one canonical line per required check, from the retained outputs")
    s.add_argument("--task", required=True)
    s.add_argument("--tree", default=".")
    s.add_argument("--brief")
    s.add_argument("--report")
    s.add_argument("--range")
    try:
        a = ap.parse_args(argv)
    except SystemExit as e:
        return 2 if e.code else 0
    return cmd_run(a) if a.mode == "run" else cmd_summary(a)


if __name__ == "__main__":
    sys.exit(main())
