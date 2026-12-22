#!/usr/bin/env python3
"""Report fill (m7-reportfill1, user 2026-11-26 token savings item 9.5): the mechanical parts of a coder's report, read from git, the
tree and the task's retained runs, printed as Markdown ready to paste, so the coder writes only the prose.

  .venv/bin/python tools/reportfill.py BASE [TIP] [--task ID] [--brief BRIEF] [--report REPORT] [--tree DIR] [--no-tiers]
                                       [--no-progress] [--farm-line LINE] [--gate SNAPSHOT]

TIP defaults to HEAD; both are read in the tree (default: the current directory's worktree). Printed, in this order:

  `Review range: `BASE..TIP`` with both full shas: the field tools/reportlint.py reads ([T2] the tip is HEAD, [M1] two revisions);
      when TIP is BASE (a report-only or research task, no commit) `Review range: `BASE..BASE` (empty: report only)` (m7-retrotool35).
  `## Commits`: the range's first-parent commits, oldest first, `- `sha10` subject`; a merge is marked with the parent(s) it merged
      and whether that parent is on master (a Step 0 merge); then git's `--shortstat` line of BASE..TIP.
  `## Tiers`: every game function whose tier moved in the range (tools/demotecheck.py `measure`: both revisions' C through the
      build's cpp, no build, no checkout), one table row per category and move with functions and bytes (sizes from the
      `expected/` objects), the functions themselves listed under it; then `make progress`'s figures for the categories that
      moved, BASE -> tip (tools/progress.py on the tree when the tree is TIP with no uncommitted change under src/ or include/;
      BASE is the tip's counts with each move undone, the function set being the disc's). A range that changes no game C says so.
  `## Checks`: `tools/checksummary.py summary --task ID --range BASE..TIP [--brief BRIEF] [--report REPORT]` exactly as printed:
      one canonical result line per retained run (make check, make pc-check's file count, formlint, devicelint, fakematch, ...),
      the brief's required checks marked MISSING when not retained. Without `--task` the section says how to get it.
  `## Per-commit make check` (m7-slpre1, sesslog 2026-12-07 item 3: [H1]/[T1]/[U1] lines generated, never typed): one row per
      code commit of the range (a make-check input changed: reportaudit.covered, as tools/commitgate.py) and one for the tip, each
      `- make check at `SHA`: exit 0 (MJS JOB; submitted ...)` from the recorded runs: the task's commitgate snapshot
      (`tools/commitgate.py --range BASE..TIP --task ID --collect-only`, default `.team/commitgate-<stem>.txt`, or `--gate FILE`)
      read with commitgate's own attribution (its log lines, a propagating job's exit status, checksummary records). A red or
      missing run is printed as such, with what to do; never a pass. A documents-only range says it needs none (RETRO-Q1).
  The `Tested:` line for the end of the report (above `STATUS:`): `Tested: <full TIP> (make check, make pc-check; local test: lane
      tip, orchestrator)` ([C23]); when the snapshot holds a green `make check` of TIP, its MJS job is named in it; with
      `--farm-line` the farm line quoted whole ([C25]).

It decides nothing: no verdict, no STATUS line, no prose. Each part that cannot be read says so on its own line (`reportfill: ...`)
and the rest is still printed. Exit 0, 2 when BASE or TIP is not a commit of the tree. Tests: tests/test_reportfill.py.
"""
from branches import integration_branch
import argparse
import collections
import os
import subprocess
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
import gitrec  # noqa: E402

LABEL = {"asm": "ASM", "functional": "FUNCTIONAL", "handasm": "HANDASM", "ps1exact": "PS1EXACT", "fakematch": "FAKEMATCH",
         "matching": "MATCHING", None: "MISSING"}
LIST_MAX = 60           # functions listed under the tier table; more are counted, not listed


class Error(Exception):
    pass


def git(tree, *args, check=True):
    r = subprocess.run(["git", *args], cwd=tree, capture_output=True, text=True)
    if check and r.returncode:
        raise Error(f"git {' '.join(args)}: {r.stderr.strip() or 'failed'}")
    return r.stdout.strip() if r.returncode == 0 else None


def resolve(tree, rev):
    sha = git(tree, "rev-parse", "--verify", "--quiet", f"{rev}^{{commit}}", check=False)
    if not sha:
        raise Error(f"`{rev}` is not a commit of {tree}")
    return sha


def commits(tree, base, tip):
    """[(sha, subject, [merged parent shas])] of the first-parent commits BASE..TIP, oldest first."""
    try:
        rows = gitrec.log(tree, ("%H", "%P", "%s"), "--first-parent", "--reverse", f"{base}..{tip}")
    except gitrec.GitRecordError as e:
        raise Error(str(e)) from e
    return [(sha, subject, parents.split()[1:]) for sha, parents, subject in rows]


def commit_section(tree, base, tip):
    lines = ["## Commits", ""]
    cs = commits(tree, base, tip)
    master = git(tree, "rev-parse", "--verify", "--quiet", f"{integration_branch()}^{{commit}}", check=False)
    on_master = set((git(tree, "rev-list", "--first-parent", master, check=False) or "").split()) if master else set()
    for sha, subject, merged in cs:
        tag = ""
        if merged:
            where = [f"`{p[:10]}`" + (f" (on {integration_branch()})" if p in on_master else "" if not master else f" (not on {integration_branch()})") for p in merged]
            tag = " (merge of " + ", ".join(where) + ")"
        lines.append(f"- `{sha[:10]}` {subject}{tag}")
    if not cs:
        lines.append("- none (the range holds no commit)")
    stat = git(tree, "diff", "--shortstat", base, tip, check=False)
    lines += ["", f"Diff {base[:10]}..{tip[:10]}: {stat.strip() if stat else 'no file changed'}.", ""]
    return lines


def unit_maps(tree):
    """({link: {name: size}}, {link: category}) from objdiff.json's units and their expected objects; missing objects are skipped."""
    import progress
    sizes, cats, missing = collections.defaultdict(dict), {}, 0
    for unit in progress.load_units(tree):
        link = unit["name"].split("/", 1)[0]
        cats.setdefault(link, unit["category"])
        try:
            sizes[link].update(progress.object_functions(Path(tree) / unit["target"]))
        except (FileNotFoundError, OSError):
            missing += 1
    return sizes, cats, missing


def tier_moves(tree, base, tip):
    """[(link, base name, tip name, from tier, to tier)] of the functions whose tier moved BASE..TIP (demotecheck's pairing), and the
    number of unit files read."""
    import demotecheck
    pairs, nfiles = demotecheck.measure(tip, base, cwd=tree)
    return [p for p in pairs if p[3] != p[4]], nfiles


def tip_progress(tree, tip):
    """progress.totals of the tree, or (None, why) when the tree is not TIP or has uncommitted game C."""
    head = git(tree, "rev-parse", "HEAD", check=False)
    if head != tip:
        return None, f"the tree's HEAD {str(head)[:10]} is not the tip"
    dirty = git(tree, "status", "--porcelain", "--", "src", "include", check=False)
    if dirty:
        return None, "the tree has uncommitted changes under src/ or include/"
    import progress
    per_unit = []
    try:
        for unit in progress.load_units(tree):
            per_unit.append((unit, progress.measure_unit(tree, unit, fakematch_tier=True)))
    except FileNotFoundError as e:
        return None, f"{e.filename} is missing (run `make expected`)"
    except Exception as e:  # noqa: BLE001  progress's scan or cpp failed: said, never a figure
        return None, f"tools/progress.py failed: {e}"
    return progress.totals(per_unit), None


def tier_section(tree, base, tip, want_progress=True):
    lines = ["## Tiers", ""]
    try:
        moves, nfiles = tier_moves(tree, base, tip)
    except Exception as e:  # noqa: BLE001  demotecheck's Error, a cpp failure: said, the rest still printed
        return lines + [f"reportfill: tier moves not measured ({e})", ""]
    if not moves:
        return lines + [f"No function changed tier in the range ({nfiles} unit file(s) read; tools/demotecheck.py).", ""]
    sizes, cats, missing = unit_maps(tree)
    rows = collections.Counter()
    nbytes = collections.Counter()
    unsized = 0
    for link, bname, tname, bt, tt in moves:
        key = (cats.get(link, "?"), bt, tt)
        rows[key] += 1
        size = sizes.get(link, {}).get(tname or bname)
        if size is None:
            unsized += 1
        else:
            nbytes[key] += size
    lines += ["| category | from | to | functions | bytes |", "|---|---|---|---:|---:|"]
    for (cat, bt, tt), n in sorted(rows.items(), key=lambda kv: (kv[0][0], kv[0][1], str(kv[0][2]))):
        lines.append(f"| {cat} | {LABEL[bt]} | {LABEL[tt]} | {n} | {nbytes[(cat, bt, tt)]:,} |")
    up = sum(1 for *_, bt, tt in moves if tt and RANK[tt] > RANK[bt])
    lines += ["", f"{up} function(s) moved up a tier, {len(moves) - up} down or missing ({nfiles} unit file(s) read; "
                  "tools/demotecheck.py)." + (f" {unsized} function(s) have no size in expected/ (not in the byte column)."
                                             if unsized else ""), ""]
    for link, bname, tname, bt, tt in moves[:LIST_MAX]:
        ren = f" (now {tname})" if tname and tname != bname else ""
        size = sizes.get(link, {}).get(tname or bname)
        lines.append(f"- {link}:{bname}{ren} {LABEL[bt]} -> {LABEL[tt]}" + (f", {size:,} B" if size is not None else ""))
    if len(moves) > LIST_MAX:
        lines.append(f"- ... and {len(moves) - LIST_MAX} more")
    lines.append("")
    if want_progress:
        lines += progress_lines(tree, tip, moves, sizes, cats)
    return lines


# tools/demotecheck.py's order: HANDASM (tools/handasm.py) ranks with FUNCTIONAL, PS1EXACT between FUNCTIONAL and FAKEMATCH.
RANK = {"asm": 0, "functional": 1, "handasm": 1, "ps1exact": 2, "fakematch": 3, "matching": 4}


def progress_lines(tree, tip, moves, sizes, cats):
    import progress
    t_tip, why = tip_progress(tree, tip)
    if t_tip is None:
        return [f"reportfill: `make progress` figures not printed: {why}.", ""]
    t_base = {c: {k: list(v) for k, v in d.items()} for c, d in t_tip.items()}
    for link, bname, tname, bt, tt in moves:
        if tt is None:
            continue
        size = sizes.get(link, {}).get(tname, 0)
        for cat in (cats.get(link), "total"):
            if cat not in t_base:
                continue
            t_base[cat][tt][0] -= 1
            t_base[cat][tt][1] -= size
            t_base[cat][bt][0] += 1
            t_base[cat][bt][1] += size
    moved = {cats.get(link) for link, *_ in moves}
    out = ["`make progress` (tools/progress.py on the tip; BASE = the tip with the moves undone), BASE -> tip:", "",
           "| category | FUNCTIONAL | MATCHING | FAKEMATCH | functions % | bytes % |", "|---|---|---|---|---|---|"]
    for cat in (*progress.CATEGORIES, "total"):
        if cat != "total" and cat not in moved:
            continue
        b, t = t_base[cat], t_tip[cat]
        cells = [f"{b[k][0]} -> {t[k][0]}" for k in ("functional", "matching", "fakematch")]

        def pct(d, i):
            whole = sum(d[k][i] for k in progress.TIERS)
            return progress.pct(sum(d[k][i] for k in progress.DONE_TIERS), whole)
        cells += [f"{pct(b, 0):.2f} -> {pct(t, 0):.2f}", f"{pct(b, 1):.2f} -> {pct(t, 1):.2f}"]
        out.append(f"| {cat} | " + " | ".join(cells) + " |")
    return out + [""]


def checks_section(tree, base, tip, task, brief, report):
    lines = ["## Checks", ""]
    if not task:
        return lines + ["reportfill: no `--task`: run each check through `tools/checksummary.py run --task ID --check NAME -- COMMAND`, "
                        "then rerun reportfill with `--task ID` to print their result lines here.", ""]
    cmd = [sys.executable, str(HERE / "checksummary.py"), "summary", "--task", task, "--tree", str(tree), "--range", f"{base}..{tip}"]
    if brief:
        cmd += ["--brief", brief]
    if report and os.path.exists(report):
        cmd += ["--report", report]
    r = subprocess.run(cmd, cwd=tree, capture_output=True, text=True)
    body = r.stdout.rstrip("\n").splitlines()
    if r.returncode not in (0, 1) or not body:
        return lines + [f"reportfill: tools/checksummary.py summary failed (exit {r.returncode}): {r.stderr.strip()[:200]}", ""]
    return lines + body + [""]


def gate_section(tree, base, tip, task=None, snapshot=None):
    """(lines, the tip's green run or None): the per-commit `make check` rows from the commitgate snapshot (no MJS call here)."""
    import commitgate
    lines = ["## Per-commit make check", ""]
    try:
        code = [sha for sha, _ct, is_code in commitgate.code_commits(tree, base, tip) if is_code]
    except Exception as e:  # noqa: BLE001  a git error: said, the rest still printed
        return lines + [f"reportfill: per-commit rows not read ({e})", ""], None
    path = Path(snapshot) if snapshot else commitgate.default_snapshot(tree, task) if task else None
    if not code:
        lines.append("No commit of the range changes a make-check input (documents only, RETRO-Q1): no per-commit `make check`.")
    runs, notes = [], []
    if path is None or not path.exists():
        why = "no `--task` or `--gate FILE`" if path is None else f"no snapshot {path}"
        lines.append(f"reportfill: {why}: run `.venv/bin/python tools/commitgate.py --range {base}..{tip} --task ID --collect-only` "
                     "(host, MJS client calls only), then rerun reportfill; until then no row below is a result.")
    else:
        try:
            runs, notes = commitgate.load_snapshot(path, commitgate.range_revs(tree, base, tip), tree, task)
        except (OSError, ValueError) as e:
            lines.append(f"reportfill: snapshot {path} not read ({e})")
    rows = list(dict.fromkeys(code + [tip]))
    tip_green = None
    for sha in rows:
        own = [r for r in runs if r.get("rev") == sha]
        green = sorted((r for r in own if r.get("exit") == 0), key=lambda r: commitgate.job_time(r, "submitted") or 0)
        what = " (the tip)" if sha == tip else ""
        if green:
            lines.append(f"- make check at `{sha}`{what}: exit 0 ({commitgate.describe(green[0])})")
            if sha == tip:
                tip_green = green[0]
        elif own:
            lines.append(f"- make check at `{sha}`{what}: red, exit {own[0].get('exit')} ({commitgate.describe(own[0])}): fix it "
                         "in a new commit and check that commit")
        else:
            lines.append(f"- make check at `{sha}`{what}: no recorded run (submit `.venv/bin/python tools/mjs/run.py {sha[:10]} -d "
                         "--home-only ... -- make check` from this worktree, then collect the snapshot again)")
    lines += [f"reportfill: commitgate note: {n}" for n in notes]
    return lines + [""], tip_green


def tested_line(tip, farm_line=None, tip_run=None):
    if farm_line:
        return f"Tested: {tip} ({farm_line.strip()})"
    job = f" (MJS {tip_run['job']}, exit 0)" if tip_run and tip_run.get("job") else ""
    return f"Tested: {tip} (make check{job}, make pc-check; local test: lane tip, orchestrator)"


def fill(tree, base, tip, task=None, brief=None, report=None, tiers=True, want_progress=True, farm_line=None, snapshot=None):
    """The Markdown, as a list of lines."""
    # m7-retrotool35 (retro 2026-12-19 #2): a report-only or research task (no commit: BASE is TIP) gets its field already filled, the base
    # twice with reportlint's marker, so [Y1] and [M1] read a declared empty range instead of a missing one
    lines = [f"Review range: `{base}..{tip}`" + (" (empty: report only)" if base == tip else ""), ""]
    lines += commit_section(tree, base, tip)
    if tiers:
        lines += tier_section(tree, base, tip, want_progress)
    lines += checks_section(tree, base, tip, task, brief, report)
    gate, tip_run = gate_section(tree, base, tip, task, snapshot)
    lines += gate
    lines += ["Put this line above `STATUS:` (the last check lines, then it):", "", tested_line(tip, farm_line, tip_run)]
    return lines


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.split("\n\n")[0])
    ap.add_argument("base")
    ap.add_argument("tip", nargs="?", default="HEAD")
    ap.add_argument("--task", help="the Servbot task id (mml-m7-x-r1): its retained runs give the Checks section")
    ap.add_argument("--brief", help="the task's brief: its required checks are marked MISSING when not retained")
    ap.add_argument("--report", help="the report: the .team/ outputs it names are read too")
    ap.add_argument("--tree", default=".", help="the worktree to read (default: the current directory)")
    ap.add_argument("--no-tiers", action="store_true", help="skip the Tiers section (no demotecheck, no progress)")
    ap.add_argument("--no-progress", action="store_true", help="skip the `make progress` figures")
    ap.add_argument("--farm-line", help="a `pc-functest FARM: ...` line to quote whole on the Tested line")
    ap.add_argument("--gate", help="the commitgate snapshot to read (default: .team/commitgate-<task stem>.txt with --task)")
    a = ap.parse_args(argv)
    tree = git(a.tree, "rev-parse", "--show-toplevel", check=False)
    if not tree:
        print(f"reportfill: {a.tree} is not in a git worktree", file=sys.stderr)
        return 2
    try:
        base, tip = resolve(tree, a.base), resolve(tree, a.tip)
    except Error as e:
        print(f"reportfill: {e}", file=sys.stderr)
        return 2
    print("\n".join(fill(tree, base, tip, a.task, a.brief, a.report, not a.no_tiers, not a.no_progress, a.farm_line, a.gate)))
    return 0


if __name__ == "__main__":
    sys.exit(main())
