#!/usr/bin/env python3
"""Print and drain a wakeloop unread queue, oldest event first."""
import argparse
from contextlib import contextmanager
from datetime import datetime
import fcntl
import json
from pathlib import Path
import sys
from tempfile import NamedTemporaryFile

ROOT = Path(__file__).resolve().parents[2]
MAX_UNREAD = 200


@contextmanager
def locked_queue(orch, name):
    orch.mkdir(parents=True, exist_ok=True)
    # Lock a stable file. The queue itself is replaced on every update.
    with (orch / f"{name}-unread.lock").open("a") as lock:
        fcntl.flock(lock, fcntl.LOCK_EX)
        path = orch / f"{name}-unread.json"
        try:
            state = json.loads(path.read_text(encoding="utf-8"))
        except FileNotFoundError:
            state = {"events": [], "dropped": 0}
        yield path, state


def save_queue(path, state):
    with NamedTemporaryFile(mode="w", encoding="utf-8", dir=path.parent, prefix=f".{path.name}.", delete=False) as tmp:
        scratch = Path(tmp.name)
        try:
            json.dump(state, tmp, ensure_ascii=False)
            tmp.write("\n")
            tmp.close()
            scratch.replace(path)
        finally:
            scratch.unlink(missing_ok=True)


def append_event(orch, name, text):
    with locked_queue(orch, name) as (path, state):
        events = state["events"]
        events.append([datetime.now().astimezone().isoformat(timespec="seconds"), text])
        overflow = max(0, len(events) - MAX_UNREAD)
        del events[:overflow]
        state["dropped"] += overflow
        save_queue(path, state)


def unread_count(orch, name):
    with locked_queue(orch, name) as (_, state):
        return len(state["events"])


def drain(orch, name, output):
    with locked_queue(orch, name) as (path, state):
        if not state["events"] and not state["dropped"]:
            return
        if state["dropped"]:
            print(f"WARNING: dropped {state['dropped']} oldest unread event(s) at the {MAX_UNREAD}-event cap.", file=output)
        for date, text in state["events"]:
            print(f"## {date}\n\n{text}", file=output)
        # Keep the queue if writing or flushing the output fails.
        output.flush()
        save_queue(path, {"events": [], "dropped": 0})


def main(argv=None, root=ROOT):
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--name", default="wake", help="wakeloop queue name (default: wake)")
    args = parser.parse_args(argv)
    drain(Path(root) / ".team/orch", args.name, sys.stdout)


if __name__ == "__main__":
    main()
