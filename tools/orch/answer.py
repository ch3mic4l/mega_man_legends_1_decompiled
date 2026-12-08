#!/usr/bin/env python3
"""Save a user answer the moment it arrives (task m7-sluser1, session-log review 2026-12-07 item 8: 3 answers were lost to a cycle).

  .venv/bin/python tools/orch/answer.py QID "the user's words" [--at 'YYYY-MM-DD HH:MM'] [--note TEXT] [--root DIR]

Three writes, each atomic (temporary file + rename, under `.team/orch/answer.lock`):
  1. `.team/orch/questions-next.md`: a line `- **QID ANSWERED HH:MM YYYY-MM-DD (user): "WORDS"** NOTE` right under the `## LIVE LIST`
     heading (the open question's own lines stay; the orchestrator closes them when it acts). No LIVE LIST heading: exit 2, nothing written.
  2. `.team/orch/decisions/YYYY-MM-DD.md` (the answer's date): the line `- HH:MM QID: "WORDS"` NOTE appended (the file is created).
  3. `.team/orch/last-answer.json` (`{"time": epoch, "qid", "at", "words"}`): `tools/session_cycle.py` refuses to cycle within 5 minutes
     of it.
"WORDS" is the user's text kept verbatim (m7-sluser1fix1): a JSON string literal (`json.dumps`, non-ASCII kept), so double quotes,
backslashes, repeated spaces and newlines are escaped on the one line and `json.loads` gives the exact text back (`words_in()` reads it from
a line of record 1 or 2); the stamp holds the text itself under "words".
The time is now unless --at gives it. Prints what it wrote. Exit 0 saved, 2 refused (no live list, empty QID/words). Tests:
tests/test_orch_answer.py.
"""
import argparse
import fcntl
import json
import os
import re
import sys
import tempfile
import time
from datetime import datetime
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
LIVE = re.compile(r"^## LIVE LIST\b.*$", re.M)
QID = re.compile(r"[A-Za-z0-9][A-Za-z0-9_.+-]*")
LAST = ".team/orch/last-answer.json"


def write_atomic(path, text):
    path.parent.mkdir(parents=True, exist_ok=True)
    fd, tmp = tempfile.mkstemp(dir=path.parent, prefix=f".{path.name}.")
    with os.fdopen(fd, "w") as f:
        f.write(text)
    os.replace(tmp, path)


def last_answer(root=ROOT):
    """(epoch, qid) of the last saved answer, or None (no file, unreadable)."""
    try:
        d = json.loads((Path(root) / LAST).read_text())
        return float(d["time"]), str(d.get("qid", ""))
    except (OSError, ValueError, KeyError, TypeError):
        return None


def quote(words):
    """The user's words as one JSON string literal: `"..."` with quotes, backslashes and control characters escaped; nothing else changes."""
    return json.dumps(words, ensure_ascii=False)


WORDS_AT = re.compile(r'(?:\(user\): |^- \d\d:\d\d \S+: )(?=")')


def words_in(line):
    """The exact words saved in a live-list or decisions-log line written by save() (None when the line holds none)."""
    m = WORDS_AT.search(line)
    if not m:
        return None
    try:
        return json.JSONDecoder().raw_decode(line, m.end())[0]
    except ValueError:
        return None


def save(root, qid, words, at, note=""):
    """Write the three records; returns the lines written. ValueError when there is no LIVE LIST heading."""
    orch = Path(root) / ".team/orch"
    q = orch / "questions-next.md"
    text = q.read_text() if q.exists() else ""
    m = LIVE.search(text)
    if not m:
        raise ValueError(f"{q}: no '## LIVE LIST' heading; nothing written")
    shown = quote(words)                                     # lossless: escaped only for the one-line records, never rewritten
    tail = f" {note.strip()}" if note and note.strip() else ""
    live = f'- **{qid} ANSWERED {at:%H:%M %Y-%m-%d} (user): {shown}** (saved by tools/orch/answer.py){tail}\n'
    rest = text[m.end():]
    write_atomic(q, text[:m.end()] + "\n" + live + (rest[1:] if rest.startswith("\n") else rest))
    log = orch / "decisions" / f"{at:%Y-%m-%d}.md"
    old = log.read_text() if log.exists() else f"# User answers {at:%Y-%m-%d} (tools/orch/answer.py)\n\n"
    entry = f'- {at:%H:%M} {qid}: {shown}{tail}\n'
    write_atomic(log, old + ("" if old.endswith("\n") else "\n") + entry)
    write_atomic(Path(root) / LAST, json.dumps({"time": at.timestamp(), "qid": qid, "at": f"{at:%Y-%m-%d %H:%M}", "words": words}) + "\n")
    return [f"{q}: {live.strip()}", f"{log}: {entry.strip()}", f"{Path(root) / LAST}: {at:%Y-%m-%d %H:%M}"]


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("qid", help="the question's id (e.g. SESSLOG-Q1)")
    ap.add_argument("words", help="the user's words, as said")
    ap.add_argument("--at", help="'YYYY-MM-DD HH:MM' (default: now)")
    ap.add_argument("--note", default="", help="text after the answer (e.g. '= (a)', the task queued)")
    ap.add_argument("--root", default=str(ROOT), help="the checkout whose .team/orch is written (default: this one)")
    a = ap.parse_args(argv)
    if not QID.fullmatch(a.qid) or not a.words.strip():
        print("answer: QID must be a word (letters, digits, -_.+) and the words not empty", file=sys.stderr)
        return 2
    at = datetime.strptime(a.at, "%Y-%m-%d %H:%M") if a.at else datetime.now()
    orch = Path(a.root) / ".team/orch"
    orch.mkdir(parents=True, exist_ok=True)
    with open(orch / "answer.lock", "a+") as lock:
        fcntl.flock(lock, fcntl.LOCK_EX)
        try:
            lines = save(a.root, a.qid, a.words, at, a.note)
        except ValueError as e:
            print(f"answer: {e}", file=sys.stderr)
            return 2
    for ln in lines:
        print(f"answer: saved {ln}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
