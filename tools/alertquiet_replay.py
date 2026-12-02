#!/usr/bin/env python3
"""Read-only replay of recorded alert emissions; no historical alert candidates are invented.

Park evidence comes from Servbot's task-start/park/ready events and job lifetimes.
Acceptance uses the production key/subject and starvation model/alias matcher.
Counts therefore describe recorded emissions, not a counterfactual full scheduler run.
"""
import argparse
from collections import Counter
from datetime import datetime
import json
from pathlib import Path
import sqlite3

import flowreport as fr
import flowstore


def replay(flow_db, servbot_db, event_log, day):
    store = flowstore.FlowStore.open_ro(flow_db)
    if store is None:
        raise ValueError("flow history is missing")
    try:
        with sqlite3.connect(f"file:{Path(servbot_db).resolve()}?mode=ro", uri=True) as con:
            jobs = {r[0]: r[1:] for r in con.execute("SELECT id, task, created, finished FROM jobs")}
        transitions = []
        for line in Path(event_log).read_text().splitlines():
            parts = line.split()
            if len(parts) < 4 or parts[2] != "queue=mml":
                continue
            if parts[1] not in ("task-start", "task-park", "task-ready", "task-done", "task-fail", "task-cancel"):
                continue
            fields = dict(p.split("=", 1) for p in parts[3:] if "=" in p)
            transitions.append((datetime.fromisoformat(parts[0]).timestamp(), parts[1], fields))
        transitions.sort(key=lambda r: r[0])
        figures = [(at, json.loads(raw)) for at, raw in store.con.execute("SELECT time, figures FROM runs ORDER BY time,id")]
        counts, parked_drop, accepted_drop = Counter(), Counter(), Counter()
        panes, parked, cursor, fi, current = {}, {}, 0, 0, {}
        emitted = {}
        for at, key, subject, kind, text in store.alert_events():
            while cursor < len(transitions) and transitions[cursor][0] <= at:
                _, action, fields = transitions[cursor]
                task = fields.get("id")
                if action == "task-start":
                    panes[task] = fields.get("pane")
                    parked.pop(task, None)
                elif action == "task-park":
                    parked[task] = (panes.get(task), fields.get("jobs", "").split(","))
                else:
                    parked.pop(task, None)
                cursor += 1
            while fi < len(figures) and figures[fi][0] <= at:
                current = figures[fi][1]
                fi += 1
            pair = key, subject
            if kind == "cleared":
                emitted.pop(pair, None)
                continue
            in_day = datetime.fromtimestamp(at).strftime("%Y-%m-%d") == day
            if in_day:
                counts[key] += 1
            reserved = key == "coder_starved_minutes" and any(
                pane == subject and any(j in jobs and jobs[j][0] == task and jobs[j][1] <= at
                                        and (jobs[j][2] is None or jobs[j][2] > at) for j in ids)
                for task, (pane, ids) in parked.items())
            if reserved:
                if in_day:
                    parked_drop[key] += 1
                continue
            alert = [(key, subject, text)]
            accepted = fr.accepted_alerts(store, alert, current, at - 0.000001, 6)
            # Replay only the new acceptance hold, preserving historical emission timing otherwise.
            record = accepted.get(pair)
            if record and record[1] and 0 <= at - max(emitted.get(pair, record[0]), record[0]) < 6 * 3600:
                if in_day:
                    accepted_drop[key] += 1
                continue
            emitted[pair] = at
        return counts, parked_drop, accepted_drop
    finally:
        store.close()


def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--flow-db", required=True)
    ap.add_argument("--servbot-db", required=True)
    ap.add_argument("--events", required=True)
    ap.add_argument("--date", required=True)
    args = ap.parse_args()
    counts, parked, accepted = replay(args.flow_db, args.servbot_db, args.events, args.date)
    print("key | recorded | dropped parked-live-job | dropped accepted | retained")
    for key in sorted(counts):
        print(f"{key} | {counts[key]} | {parked[key]} | {accepted[key]} | {counts[key] - parked[key] - accepted[key]}")
    print(f"replay: {sum(counts.values())} recorded; {sum(parked.values())} parked-live-job + {sum(accepted.values())} accepted = "
          f"{sum(parked.values()) + sum(accepted.values())} dropped; {args.date} local time; production disposition matcher")


if __name__ == "__main__":
    main()
