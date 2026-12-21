# Handoff template (orchestrator)

`HANDOFF.md` is a snapshot, not a log: about 8 KB at most (m7-slorch1; sesslog 2026-12-07 item 4 measured 53 KB, ten "NEW hh:mm"
sections of one day in 270 of 372 lines, read twice in 64 sessions). On each cycle archive the old file as
`handoffs/HANDOFF-<YYYY-MM-DD-HHMM>.md`, then write the new one from this shape, keeping nothing of the old "what happened"
text. Recipes and lessons live in [orch-recipes](orch-recipes.md), standing rulings in the memory and `docs/lane-rules*.md`;
neither is copied here. Copy the block below, without the fence.

```markdown
# Handoff

Written: YYYY-MM-DD HH:MM PST by <pane>, cycled on <reason>. Previous: `handoffs/HANDOFF-<stamp>.md`.
Start-up: `.venv/bin/python tools/orch/status.py`; recipes on demand: `docs/orch-recipes.md`.

## State (at most 15 lines)
- Gate: last pushed N (SHA), next N+1; merges in flight (tip, MJS ID).
- Lanes: only what the digest cannot show (a model switch under way, a pane to relaunch, a held tip and why).
- Watchers and timers started this session (unit name, what fires it).

## Next 3 actions
1. ...
2. ...
3. ...

## Open questions for the user
- ID: question; recommendation; default and when it applies (pointer to `questions-next.md`).

## Dated duties (only those still open)
- Letter: what, when, how (pointer to `.team/orch/dated-duties.md`).

## Must-read pointers
- Note files the user asked to be named in every handoff, one line each (path + why).
```
