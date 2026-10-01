# Agent team (Herdr)

Three Herdr panes (plus an optional fourth, below) share this repo and this CLAUDE.md:

- **mml-orchestrator** — the user's Claude session. Talks to the user, breaks work into tasks,
  delegates to the coder, and routes every diff to the reviewer before it's committed.
- **mml-coder** — Claude Sonnet 5.5, high effort. Implements one task at a time in its own pane.
- **mml-reviewer** — Codex (`gpt-6-astra`, medium effort). Reviews diffs; never edits or commits.

- **mml-automater** (optional) — a Claude session the user launches by hand (`MML_ROLE=automater
  MML_TEAM=0`). `tools/team.sh` never creates, briefs or closes it.

`tools/team.sh` (run automatically by the `SessionStart` hook, or by hand to restart) creates and
briefs the coder and reviewer panes. See `CLAUDE.md`'s "Agent team (Herdr)" section for how it's
wired up.

**Layout.** When `mml-automater` resolves to a live pane in the orchestrator's tab, the script builds an
equal 2×2 grid: the coder is split right of the orchestrator and the reviewer right of the automater
(both `--ratio 0.5`), then it reads `herdr pane layout` and fixes any split whose stored ratio is off
0.5 (beyond a small tolerance) with `herdr pane resize`; a failed fix is a logged WARN, never fatal.

```
orchestrator | coder
-------------+---------
automater    | reviewer
```

With no automater, one in another tab, or a failed or ambiguous lookup, it falls back to the 3-pane
layout (coder right of the orchestrator, reviewer down from the coder). The automater is never closed:
the name-based close names only coder/reviewer, and the orphan pass and the `EXIT` trap refuse any
pane whose current agent name is `mml-automater`, even if a recorded `pane_id`/`terminal_id` matches.

## Report files and `tools/await.sh`

Workers never call `herdr`. Inside Codex, every command runs in one shared `codex app-server`
daemon that inherits the env of whichever Codex process started it — not necessarily this project's
pane — and its workspace-write sandbox blocks `connect()` to the Herdr socket regardless. So a
worker finishes a task by writing a report file under `.team/` (gitignored; see `.gitignore`) instead
of waking the orchestrator directly:

- The coder writes `.team/<task>-r<N>-report.md`, ending with a line `STATUS: DONE` or
  `STATUS: BLOCKED`.
- The reviewer writes `.team/<task>-r<N>-review.md`, ending with a line `VERDICT: APPROVE` or
  `VERDICT: CHANGES REQUESTED`.

`<task>` names the unit of work and stays constant across a task's whole lifetime; `<N>` is an
attempt counter the orchestrator picks fresh for *every* dispatch, including a fix round after
CHANGES REQUESTED and a re-review after that fix — never reuse a path. The orchestrator names the
exact path in each prompt it gives a worker, so both sides agree on it, and never deletes an old
attempt's file (a fast worker could race a delete with writing the new one — the unique path per
attempt is what keeps `await.sh` from ever matching a stale report, not cleanup). Like `HANDOFF.md`,
these files are local session state and must never contain asm or game bytes.

The orchestrator waits with `tools/await.sh <file> <extended-regex> [agent]`, run in the background
(e.g. Claude Code's `Bash` tool with `run_in_background`) so it spends no tokens polling. It polls
every 15s until `<file>` is non-empty and a line matches `<regex>` (e.g.
`'^STATUS: (DONE|BLOCKED)$'`), then, if `[agent]` is given, calls `herdr agent wait <agent> --until
idle --until done` — a worker can keep editing after writing its report, so the marker line alone
isn't proof it's done. Only then does it print the file. A single 2h overall deadline (
`AWAIT_TIMEOUT_SECONDS` to override) covers both phases; it exits nonzero with a clear message if the
file never matches in time, if the agent wait fails or times out, or if the deadline otherwise
expires — a failed or timed-out agent wait is never swallowed into a successful print, since that
would tell the orchestrator the worker is done when it may still be editing.

## Loop

1. Orchestrator gives the coder one task, naming the report path with a fresh attempt number (e.g.
   `.team/foo-r1-report.md`), and starts `tools/await.sh .team/foo-r1-report.md
   '^STATUS: (DONE|BLOCKED)$' mml-coder` in the background.
2. Coder implements it, runs relevant checks, leaves it uncommitted, writes the report file, then
   replies in its pane with the path and one line.
3. `await.sh` returns with the report; orchestrator sends the diff to the reviewer, naming the review
   path with the same attempt number (e.g. `.team/foo-r1-review.md`), and starts
   `tools/await.sh .team/foo-r1-review.md '^VERDICT: ' mml-reviewer` in the background.
4. Reviewer reviews the diff, writes the review file (its only write, anywhere), then replies in its
   pane with the path and one line.
5. If CHANGES REQUESTED: orchestrator gives the coder a fix task naming a new report path with the
   next attempt number (`.team/foo-r2-report.md`); go to 1 with that number.
6. On APPROVE: orchestrator (or coder, if told to) commits per CLAUDE.md's commit rules.

## Herdr restarts

Herdr restarts its server occasionally and restores every pane via `claude --resume` / `codex
resume`. Pane names (`mml-orchestrator`, `mml-coder`, `mml-reviewer`, `mml-automater`) survive a restart; per-pane env
set with `pane split --env` (`MML_ROLE`) does not. Inside Codex this is worse than a simple loss: the
env a worker sees belongs to whichever Codex process started the shared `app-server` daemon, which
may be a pane from a different project entirely. So `MML_ROLE` is only ever a fast-path hint, never
load-bearing: `tools/team.sh`'s `should_run()` checks our own pane's Herdr agent name
(`herdr agent get "$HERDR_PANE_ID"` → `.result.agent.name`) and refuses to act as orchestrator from a
pane named `mml-coder`, `mml-reviewer` or `mml-automater` (the automater's `MML_TEAM=0` is lost the same way), or if that lookup itself fails — ambiguity must block, not
default through, since acting as orchestrator from a worker pane is destructive (it closes and
recreates the whole team).

## Orphan pane cleanup

Step 2's name-based close only finds a worker pane if `herdr agent list` still knows its agent
name. If a worker's agent process exits on its own (e.g. Codex self-updating and quitting) before
`tools/team.sh` next runs, the pane survives as a nameless bare shell that the name-based pass
can't see, and every later run adds a new worker pane beside it. To catch that, `tools/team.sh`
records `role pane_id terminal_id` for every pane it creates in
`${XDG_CACHE_HOME:-$HOME/.cache}/mml-team.panes`, and on the next run closes any live pane whose
`pane_id` *and* `terminal_id` both match a recorded entry (pane ids can be reused after a Herdr
restart, so `pane_id` alone isn't enough evidence it's the same pane) before truncating the file
for its own fresh entries. If the script itself dies partway through creating panes, an `EXIT` trap
closes whatever it created this run instead of leaving it for the next run to find by name (which
won't exist if the agent start itself is what failed) — it re-checks each pane's `pane_id` and
`terminal_id` against a fresh `herdr pane get` immediately before closing (never our own pane, and
never on a failed or ambiguous lookup: an identity check that can't be confirmed is left alone, not
closed). Starting, renaming and briefing `mml-reviewer` share one bounded, narrow-retry helper
(`REVIEWER_START_ATTEMPTS` total attempts per step; the brief gets its own count of that many). The start and
`/rename` retry only in two cases, restarting the agent in the same pane: Codex exited from a self-update in
between (`agent_not_running`), or the restart is refused with `agent_name_taken` because the dead Codex's
registration still holds `mml-reviewer` on the very pane this run created. For the second case the script
first checks `herdr agent list`: the name must have exactly one holder, with `pane_id` *and* `terminal_id`
equal to the reviewer pane it created, and only then frees it with `herdr agent rename <pane_id> --clear`
(addressed by pane id; the narrowest mechanism, as `pane release-agent` releases the whole pane's agent
authority). A name held by any other pane, a failed lookup, or any other error, from either the start itself
or a restart triggered during `/rename` recovery, still dies immediately.

The reviewer brief (step 6) is retried the same way, because Codex can exit *after* `/rename` (seen on
2026-10-01: the brief got `agent_not_found` and the run closed both workers). A failed brief is retried only
for `agent_not_running` (our reviewer pane must still exist with the `pane_id` and `terminal_id` this run
recorded) or `agent_not_found`, and the latter only when the registration is truly gone: our pane is intact
(same `pane_id` and `terminal_id` per `herdr pane get`) **and** `herdr agent list` shows nobody holding
`mml-reviewer` and no agent at all on our pane. A name held by another pane, an agent on our pane, our pane
gone or changed, or a failed or unparseable lookup dies at once. Both lookups are validated strictly: every
`agents` entry must be an object with a nonempty string `pane_id` and a `name` that is a string or absent
(herdr omits it for an unnamed agent), and `pane get` must return string `pane_id` and `terminal_id`; one
malformed entry or field makes the lookup ambiguous (not vacant, no restart), while a well-formed empty
array stays vacant. A qualifying failure redoes the whole
reviewer bring-up in the same pane (start, with the usual stale-name handling, then `/rename`) and briefs
again; if the brief keeps failing, the run dies after the bound and the cleanup trap closes only the panes it
created. The coder start and brief have no such retry: nothing observed shows Claude Code exiting under us
(the 2026-10-01 coder started and was briefed normally), so there is no evidence of a herdr error code
that would tell such an exit from a real failure. Add one only if it is ever seen. Each retry is logged.

Only one `tools/team.sh` may build the team at a time: right after the `--background` fork (or
immediately, for a direct foreground run), it takes a non-blocking `flock` on
`${XDG_CACHE_HOME:-$HOME/.cache}/mml-team.lock`. A second run that finds the lock already held
(e.g. a rapid `/clear` firing the `SessionStart` hook more than once) logs and exits 0 rather than
racing the first to close and recreate the same panes.

## Coder brief

Follow `CLAUDE.md` strictly. Tasks arrive from the orchestrator in this pane, naming a report path
under `.team/` with a per-attempt number (e.g. `.team/foo-r1-report.md`; a fix round gets its own new
number, e.g. `.team/foo-r2-report.md` — never reuse the previous attempt's path). For each task: make
the change, run any relevant checks, and leave it **uncommitted** unless the task explicitly says to
commit. Write the exact report file the task named, ending with a line `STATUS: DONE` (files changed,
what you verified, anything uncertain) or `STATUS: BLOCKED` (the question). Never push. Then, as your
last action, reply in this pane with the report path and one line so the orchestrator can see it
without opening the file.

## Reviewer brief

Read `CLAUDE.md` and `docs/legal.md` first. Review the diff the orchestrator points you to. Report
only actionable findings, most severe first, each with a `file:line`, the problem, and a concrete
fix. Write them to the exact review path the orchestrator named under `.team/` (per-attempt number
included, e.g. `.team/foo-r1-review.md`) — your only write, anywhere — ending with a line
`VERDICT: APPROVE` or `VERDICT: CHANGES REQUESTED`. Do not edit any other file, commit, or run
destructive commands. As your last action, reply in this pane with the review path and one line.
