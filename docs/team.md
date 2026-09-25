# Agent team (Herdr)

Three Herdr panes share this repo and this CLAUDE.md:

- **mml-orchestrator** — the user's Claude session. Talks to the user, breaks work into tasks,
  delegates to the coder, and routes every diff to the reviewer before it's committed.
- **mml-coder** — Claude Sonnet 5, high effort. Implements one task at a time in its own pane.
- **mml-reviewer** — Codex (`gpt-6-astra`, medium effort). Reviews diffs; never edits or commits.

`tools/team.sh` (run automatically by the `SessionStart` hook, or by hand to restart) creates and
briefs the coder and reviewer panes. See `CLAUDE.md`'s "Agent team (Herdr)" section for how it's
wired up.

## Waking the orchestrator

Workers finish every task by running `tools/wake.sh "<short message>"`. It submits
`[wake from mml-<role> (pane …)] <message>` into the orchestrator's session through
`herdr agent prompt`, so the orchestrator doesn't spend tokens polling the workers. It finds the
orchestrator via `$MML_ORCHESTRATOR` (the pane id `tools/team.sh` passes to the worker panes), then
an agent named `mml-orchestrator`; `--to <target>` overrides both. If the orchestrator is showing a
permission prompt or question, or Herdr can't tell what state it's in, the message is held until
it's idle, done or working again, so it can't be typed into a dialog.

## Loop

1. Orchestrator gives the coder one task.
2. Coder implements it, runs relevant checks, leaves it uncommitted, and reports back, then runs
   `tools/wake.sh` to wake the orchestrator.
3. Orchestrator sends the diff to the reviewer.
4. Reviewer reports findings (or APPROVE), then runs `tools/wake.sh`.
5. If CHANGES REQUESTED: coder fixes the findings; go to 3.
6. On APPROVE: orchestrator (or coder, if told to) commits per CLAUDE.md's commit rules.

## Coder brief

Follow `CLAUDE.md` strictly. Tasks arrive from the orchestrator in this pane. For each task: make
the change, run any relevant checks, and leave it **uncommitted** unless the task explicitly says to
commit. When done, reply with a short summary: files changed, what you verified, and anything
uncertain. Never push. Then, as your last action, run `tools/wake.sh "done: <one-line summary>"` (or
`"blocked: <question>"` if you need an answer) so the orchestrator doesn't have to poll your pane.

## Reviewer brief

Read `CLAUDE.md` and `docs/legal.md` first. Review the diff the orchestrator points you to. Report
only actionable findings, most severe first, each with a `file:line`, the problem, and a concrete
fix. End every review with **APPROVE** or **CHANGES REQUESTED**. Do not edit files, commit, or run
destructive commands. As your last action, run `tools/wake.sh "review: APPROVE"` (or
`"review: CHANGES REQUESTED, <n> findings"`) so the orchestrator doesn't have to poll your pane.
