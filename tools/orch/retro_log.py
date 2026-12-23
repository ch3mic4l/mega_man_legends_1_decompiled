#!/usr/bin/env python3
"""tools/orch/retro_log.py: the orchestrator's retro log, in the flow database (task flowdb2).

What the orchestrator applied, declined or reverted from a daily retro, a flow alert it acted on and a free note: one row each in the
`retro_log` table of ORCH/flow.db. This command replaces hand edits of `.team/orch/retro-log.md`; the retro task reads the `applied` rows as
figures (tools/orch/retro_queue.py).

    .venv/bin/python tools/orch/retro_log.py add --kind applied|declined|reverted|alert|note [--date YYYY-MM-DD] [--proposal N]
                                               [--tier A|B] [--metric KEY] [--task ID] --text TEXT
    .venv/bin/python tools/orch/retro_log.py ls [--days N] [--kind KIND]

`add`: applied, declined and reverted need --date (the retro's date) and --proposal (its number); alert and note take no --proposal and --date
defaults to today. applied also needs --metric and --task (`--task none:REASON` before the task exists; a bare `none` or an empty reason is
refused); a missing one is a usage error that names it (retro 2026-12-23 #3). --metric must be a key the database has seen (`tools/flowreport.py --history KEY`); an unknown one lists the nearest.
Text, task id and imported lines go through flowstore.safe_text. The first writing run, when ORCH/retro-log.md exists, imports each non-empty
line as a `note` row (stamped with the file's time) in the same transaction and renames the file to retro-log.md.imported after the commit.
`ls`: the rows oldest first, one line each (read-only); older applied rows without a metric or task print as they are (`-`).
--orch-dir DIR (default REPO/.team/orch; --repo as in flowreport.py), --now EPOCH replace the clock.
Exit 0, or 2 with one line on stderr (also an unexpected error: `retro_log: internal error: TYPE: message`). It never creates the database:
tools/flowreport.py does that, and a version-1 database is upgraded by the first writing run (this one included).
"""
import argparse
import math
import os
import sys
import time
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import retro_queue as rq  # noqa: E402  (also puts tools/ on the path for flowstore)
import flowstore  # noqa: E402
from flowstore import StoreError  # noqa: E402

LOG_NAME = "retro-log.md"
IMPORTED_FLAG = "retro_log_imported"
MAX_PROPOSAL = 9999


class UsageError(Exception):
    pass


class Parser(argparse.ArgumentParser):
    def error(self, message):  # one line, not argparse's usage block
        print("retro_log: error: " + " ".join(message.split()), file=sys.stderr)
        raise SystemExit(2)


def finite_days(s):
    try:
        v = float(s)
    except ValueError:
        raise argparse.ArgumentTypeError(f"not a number: {s!r}")
    if not (math.isfinite(v) and v > 0):
        raise argparse.ArgumentTypeError(f"must be a finite number > 0: {s!r}")
    return v


def finite(s):
    try:
        v = float(s)
    except ValueError:
        raise argparse.ArgumentTypeError(f"not a number: {s!r}")
    if not math.isfinite(v):
        raise argparse.ArgumentTypeError(f"not a finite number: {s!r}")
    return v


def parse_args(argv):
    ap = Parser(prog="retro_log.py", description="The orchestrator's retro log (table retro_log of ORCH/flow.db).")
    ap.add_argument("--repo", help="main checkout (default: the first entry of `git worktree list`)")
    ap.add_argument("--orch-dir", help="default REPO/.team/orch (holds flow.db and the old retro-log.md)")
    ap.add_argument("--now", type=finite, help="epoch that replaces the clock")
    sub = ap.add_subparsers(dest="cmd", required=True)
    add = sub.add_parser("add", help="write one row")
    add.add_argument("--kind", required=True, choices=flowstore.RETRO_KINDS)
    add.add_argument("--date", help="the retro's date YYYY-MM-DD (default: today; required for applied, declined, reverted)")
    add.add_argument("--proposal", help="the proposal's number (applied, declined, reverted only)")
    add.add_argument("--tier", choices=("A", "B"))
    add.add_argument("--metric", help="a metric key the database has seen")
    add.add_argument("--task", help="the task id")
    add.add_argument("--text", required=True)
    ls = sub.add_parser("ls", help="list the rows, oldest first")
    ls.add_argument("--days", type=finite_days, help="only rows written in the last N days (default: all)")
    ls.add_argument("--kind", choices=flowstore.RETRO_KINDS)
    return ap.parse_args(argv)


def main(argv=None):
    """The boundary: whatever _main does not handle is one `internal error` line and exit 2, never Python's own exit 1 and traceback."""
    try:
        return _main(argv)
    except Exception as e:  # not BaseException: KeyboardInterrupt and SystemExit keep their meaning
        print(f"retro_log: internal error: {type(e).__name__}: " + " ".join(str(e).split()), file=sys.stderr)
        return 2


def _main(argv):
    try:
        a = parse_args(sys.argv[1:] if argv is None else argv)
    except SystemExit as e:
        return 2 if e.code else 0
    now = a.now if a.now is not None else time.time()
    try:
        try:
            time.strftime("%Y-%m-%d %H:%M:%S", time.localtime(now))
        except (OverflowError, OSError, ValueError):
            raise UsageError(f"--now {now!r} is not a time with a usable local date")
        if a.cmd == "add":
            fields = check_add(a, now)  # every argument is decided before the orch directory or the database is looked at
        orch = Path(a.orch_dir) if a.orch_dir else Path(a.repo or rq.main_checkout()) / ".team" / "orch"
        db = orch / flowstore.DB_NAME
        if a.cmd == "add":
            return do_add(a, orch, db, now, fields)
        return do_ls(a, db, now)
    except (rq.RetroError, StoreError, UsageError) as e:
        print("retro_log: error: " + " ".join(str(e).split()), file=sys.stderr)
        return 2


def check_add(a, now):
    """The values `add` stores, or a UsageError / RetroError (one line): the date through retro_queue.resolve_date, the proposal, the kind's
    rules, the texts through safe_text."""
    needs = a.kind in ("applied", "declined", "reverted")
    if needs and a.date is None:
        raise UsageError(f"--kind {a.kind} needs --date (the retro's date)")
    if needs and a.proposal is None:
        raise UsageError(f"--kind {a.kind} needs --proposal (its number)")
    if not needs and a.proposal is not None:
        raise UsageError(f"--kind {a.kind} takes no --proposal")
    day = rq.resolve_date(a.date, now).isoformat()
    proposal = None
    if a.proposal is not None:
        if not (a.proposal.isascii() and a.proposal.isdigit() and 1 <= int(a.proposal) <= MAX_PROPOSAL):
            raise UsageError(f"--proposal must be a whole number from 1 to {MAX_PROPOSAL}: {a.proposal!r}")
        proposal = int(a.proposal)
    if not a.text.strip():
        raise UsageError("--text must not be empty")
    for name, v in (("--metric", a.metric), ("--task", a.task)):
        if v is not None and not v.strip():
            raise UsageError(f"{name} must not be empty when given")
    if a.kind == "applied":  # retro 2026-12-23 #3 (m7-brieftext20a): an applied row without them cannot be measured
        missing = [name for name, v in (("--metric", a.metric), ("--task", a.task)) if v is None]
        if missing:
            raise UsageError(f"--kind applied needs {' and '.join(missing)} (--task none:REASON before the task exists)")
    if a.task is not None and a.task.strip().partition(":")[0].strip().lower() == "none" and not a.task.partition(":")[2].strip():
        raise UsageError(f"--task {a.task!r}: before the task exists give --task none:REASON with a reason")
    return dict(day=day, proposal=proposal, tier=a.tier or "", task=flowstore.safe_text(a.task) if a.task else "",
                text=flowstore.safe_text(a.text))


def read_old_log(orch):
    """(lines, mtime) of ORCH/retro-log.md for the one-time import: the non-empty lines as text that can be stored; (None, 0) when there is no
    such file. Bytes that are not UTF-8 are replaced, a NUL becomes `\\x00`; a directory in its place or an unreadable file is nothing to import
    (with the reason, as a note on stderr)."""
    path = orch / LOG_NAME
    if not (path.exists() or path.is_symlink()):
        return None, 0, None
    try:
        if not path.is_file():
            return None, 0, f"{path} is not a file; not imported"
        mtime = path.stat().st_mtime
        text = path.read_text(errors="replace")
    except OSError as e:
        return None, 0, f"cannot read {path}: {e.strerror or e}; not imported"
    return [flowstore.safe_text(ln) for ln in text.splitlines() if ln.strip()], mtime, None


def retire_log(orch):
    """Rename retro-log.md to retro-log.md.imported (.imported.N when that is taken): never a delete, never an overwrite. A failure is a note."""
    src = orch / LOG_NAME
    dst, n = orch / (LOG_NAME + ".imported"), 0
    while dst.exists() or dst.is_symlink():
        n += 1
        dst = orch / f"{LOG_NAME}.imported.{n}"
    try:
        os.rename(src, dst)
    except OSError as e:
        print(f"retro_log: note: cannot rename {src} to {dst.name}: {e.strerror or e}; its lines are in the database, rename it by hand", file=sys.stderr)


def do_add(a, orch, db, now, f):
    store = flowstore.FlowStore.open_existing_rw(db)
    imported = False
    try:
        with store.transaction():
            store.ensure_schema()
            if a.metric is not None and a.metric not in store.known_keys():
                raise UsageError(flowstore.unknown_key_message(a.metric, store.known_keys()))
            lines, mtime, problem = read_old_log(orch)
            if problem:
                print(f"retro_log: note: {problem}", file=sys.stderr)
            if lines is not None and store.meta_get(IMPORTED_FLAG):
                print(f"retro_log: note: {orch / LOG_NAME} was imported before and is left alone; use retro_log.py add", file=sys.stderr)
            elif lines is not None:
                store.import_notes(lines, mtime)
                imported = True
            store.add_retro_row(now, f["day"], a.kind, f["proposal"], f["tier"], a.metric or "", f["task"], f["text"])
    finally:
        store.close()
    if imported:  # committed
        retire_log(orch)
    return 0


def cell(v):
    return rq.one_line(v) if v else "-"


def do_ls(a, db, now):
    store = flowstore.FlowStore.open_ro(db)
    if store is None:
        raise StoreError(f"database {db} does not exist or is empty: no run recorded yet")
    try:
        since = None if a.days is None else now - a.days * flowstore.DAY
        rows = store.retro_rows(since, a.kind)
    finally:
        store.close()
    for t, day, kind, proposal, tier, metric, task, text in rows:
        stamp = time.strftime("%Y-%m-%d %H:%M:%S", time.localtime(t))
        print(f"{stamp} {day} {kind} {'-' if proposal is None else '#' + str(proposal)} {cell(tier)} {cell(metric)} {cell(task)}: {rq.one_line(text)}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
