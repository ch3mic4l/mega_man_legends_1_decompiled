# Agent team (Herdr)

## Current setup (moved from CLAUDE.md, 2026-10-10; it overrides older text below where they differ)

Inside Herdr, these roles share this repo: **mml-orchestrator** (you, talking to the user and
delegating), **mml-coder** (Claude Sonnet 5.5, high effort — implements), **mml-coder2** (same model and
flags, works in the git worktree `~/MML1-decomp` on branch `decomp`, managed by the orchestrator; if that
worktree is missing or not on `decomp` the team is built without it, `MML_CODER2=0` also leaves it out),
**mml-coder3** (same again, works in the git worktree `~/MML1-lane3` on branch `lane3` on the PC port; the same
rules, `MML_CODER3=0`/`MML_CODER3_DIR`), **mml-reviewer** (Codex
`gpt-6.1-sol`, high effort — reviews for all the coders, never edits or commits), **mml-reviewer2** (a second Codex reviewer
started the same way, `/rename MML Reviewer 2`; `MML_REVIEWER2=0`; its failure is not fatal to the team) and **mml-reviewer3**
(a third, `/rename MML Reviewer 3`, the same way; `MML_REVIEWER3=0`; its failure is not fatal either). The three reviewers share the
reviews (the Haiku swarm's patches make many). **mml-coder4** (lane 4, `~/MML1-lane4`) is retired (user decision 2026-10-09:
the Haiku swarm replaced the conversion lanes; the user's `.claude/settings.local.json` sets `MML_CODER4=0`, and the worktree
is gone); `team.sh` still knows it, so never dispatch to a coder4 pane.
A `SessionStart` hook runs
`tools/team.sh --background` on startup and `/clear`, which (re)creates fresh coder/coder2/coder3/reviewer/reviewer2/reviewer3 panes
automatically; set `MML_TEAM=0` to skip it, or run `tools/team.sh` by hand to restart the team. It
logs to `${XDG_CACHE_HOME:-$HOME/.cache}/mml-team.log`. Launch the orchestrator with
`claude -n "MML Orchestrator"`; `/rc` comes for free from the user-level `remoteControlAtStartup`
setting (project settings only honor `false`, so this is set in `~/.claude/settings.json`, not here).
The user may also run a hand-launched `mml-automater`; the script never closes it (it
refuses to even from the orphan and cleanup paths). The layout (user decision 2026-10-09) is a grid of equal panes, all in
one tab: the orchestrator's column on the left with the automater below it, then one column per lane numbered left to right,
each coder with its reviewer directly below:
```
orchestrator | coder    | coder2    | coder3
automater    | reviewer | reviewer2 | reviewer3
```
`tools/team.sh` builds exactly this (a lane with a missing member leaves the other alone in its column, full height; a
retired coder4, if enabled, gets a column of its own after the lanes) and closes and recreates reviewer3 with the others. An
automater that lost its `mml-automater` agent name (an unnamed agent pane in our tab titled exactly `MML Automater`) is
given the name back (`herdr agent rename <pane> mml-automater`) before the layout is built, only when exactly one candidate
passes a fresh lookup (same pane, still no name: the field absent or null, the exact title, and `pane get` agrees: same pane,
the same nonempty terminal ID in both answers, our tab). A candidate named since the listing (a nonempty name), with
another title string or in another tab is left alone; a failed or malformed lookup of any candidate (a field of the wrong
type: an empty or non-string name, a non-string or missing title, a missing, empty or unequal terminal ID) makes uniqueness unknown, so nothing is renamed (WARN) and the run goes on without the automater. Fallback, if a pane ends up out of place anyway (a
run that failed partway, a pane made by hand): move a pane from another tab with `herdr pane move <pane> --tab <tab> --split down --target-pane <pane above>`
(a move within the same tab is refused; park the pane in a new tab first), then `herdr pane swap --source-pane A --target-pane B` into place;
a reviewer3 made by hand needs `/new`, `/rename MML Reviewer 3` and the "Reviewer brief" prompt.
The hook can't set the session name or `/rc` itself, which is why the orchestrator is launched by
hand. As orchestrator: send all coding tasks to `mml-coder` (or `mml-coder2` for `decomp` work, `mml-coder3` for PC-port work, naming
absolute report paths under this checkout's `.team/`) and every diff to a reviewer (`mml-reviewer`, `mml-reviewer2` or `mml-reviewer3`) before
committing — see `docs/team.md` for the roles and the review loop. If your own pane is named
`mml-coder`, `mml-coder2`, `mml-coder3`, `mml-coder4`, `mml-reviewer`, `mml-reviewer2`, `mml-reviewer3` or `mml-automater` (the authoritative check — a Herdr restart restores pane
names but not per-pane env, so `MML_ROLE` is only ever a hint; see `docs/team.md`), you are not the
orchestrator: read `docs/team.md` and don't start the team.

**Automater role.** `mml-automater` is a Claude session (Haiku 5.5, medium effort: `--model claude-haiku-5-5 --effort medium`) that drives the orchestrator pane via `herdr`
(load the `herdr` skill; target by pane ID, since the `mml-orchestrator` agent name vanishes on `/clear`).
It does no coding, committing or pushing. When the orchestrator reports "done" (a task or batch), it:
1. prompts the orchestrator to do the end-of-session handoff (`HANDOFF.md`, archive the old one) and waits
   for "handoff done";
2. sends `/clear` to the orchestrator's pane (the `SessionStart` hook recreates the coder/coder2/coder3/reviewer/reviewer2/reviewer3 panes);
3. runs `/pickup` there with the instruction to start the next task from `HANDOFF.md`.

## Older overview

Up to eight Herdr panes (plus the optional automater, below: nine in all) share this repo and this CLAUDE.md:

- **mml-orchestrator** — the user's Claude session. Talks to the user, breaks work into tasks,
  delegates to the coders, and routes every diff to the reviewer before it's committed.
- **mml-coder** — Claude Sonnet 5.5, high effort. Implements one task at a time in its own pane, in
  this checkout.
- **mml-coder2** — the same model and flags, working in a separate git worktree (`~/MML1-decomp`, branch
  `decomp`) on batched decompilation, managed by the orchestrator. Its plan: `.team/decomp-lane-plan.md`.
- **mml-coder3** — the same model and flags again, working in a third git worktree (`~/MML1-lane3`, branch
  `lane3`) on the PC port, managed by the orchestrator.
- **mml-coder4** — the same model and flags again, working in a fourth git worktree (`~/MML1-lane4`, branch
  `lane4`): lane 4 converts main's functions to byte-matching C, easiest first (the rules are in the task
  briefs), managed by the orchestrator.
- **mml-reviewer** — Codex (`gpt-6.1-sol`, high effort). Reviews diffs for all the coders; never edits or
  commits.
- **mml-reviewer2** — a second Codex reviewer, started with the same flags and renamed `MML Reviewer 2`; it
  works in the orchestrator's checkout like the reviewer, follows the same "Reviewer brief", and takes the
  reviews the orchestrator sends it (the reviews of lane 4 and the other matching lane today).
- **mml-reviewer3** — a third Codex reviewer, the same way (`MML Reviewer 3`, `MML_REVIEWER3=0`).

Auto-compaction starts at 300k tokens for every agent: `autoCompactWindow` in `.claude/settings.json` for the
Claude sessions (orchestrator, coders, automater), `-c model_auto_compact_token_limit=300000` in `tools/team.sh`
for the reviewer.

- **mml-automater** (optional) — Claude Haiku 5.5, medium effort: a Claude session the user launches by hand
  (`MML_ROLE=automater MML_TEAM=0 claude --model claude-haiku-5-5 --effort medium -n "MML Automater"`).
  `tools/team.sh` never creates, briefs or closes it.

`tools/team.sh` (run automatically by the `SessionStart` hook, or by hand to restart) creates and
briefs the coder, coder2, coder3, coder4, reviewer, reviewer2 and reviewer3 panes. See "Current setup" above for how it's
wired up.

**Layout.** A grid of equal panes: the orchestrator's column on the left, then one column per lane, left to right,
each coder with its reviewer directly below (coder over reviewer, coder2 over reviewer2, coder3 over reviewer3, then a
retired coder4, if enabled, alone in a column of its own); every column has the same width and every pane of a column the
same height. A lane with only one member (coder2 left out, say) leaves it alone in its column, full height; a lane with neither
is dropped. With `mml-automater` alone below the orchestrator in its tab it is the orchestrator column's lower half:

```
orchestrator | coder    | coder2    | coder3
automater    | reviewer | reviewer2 | reviewer3
```

The tree is a chain of right splits, orchestrator column | (coder column | (coder3 column | (reviewer column))), so with C worker columns
the root split gives the orchestrator column 1 of C+1 (`0.25` for three worker columns, the default team; `0.3333` for two; `0.5` for one; `0.2` for four) and the split between
worker column j (numbered from 0) and the ones after it keeps 1 of C-j for column j (`0.5` for the last two columns); every down split (orchestrator over
automater, the two workers of a column) is `0.5`. The orchestrator is the pane running the script and
cannot be moved, and `herdr pane split` splits only the pane it is given, so a root right split exists only
while the automater is out of the tab: the script **parks** it (`herdr pane move <pane> --new-tab --label ...
--no-focus`; the pane id, its terminal and the running session stay as they are) and builds the columns first: the
coder is split right of the orchestrator (`--ratio` the orchestrator's share, `0.25` with three lanes), the top of
the next column (coder2, or reviewer2 when coder2 is out) right of the coder (the coder's share of the worker columns still to come: `0.3333` with three
columns), the top of the last column right of that one (`0.5`); then the second pane of each column down from its top
(`0.5`). With two lanes the shares are `0.3333` and `0.5`. That is the creation order (coder, coder2, coder3,
then reviewer, reviewer2, reviewer3 with the default team; the state file lists the panes in it). Then it **puts the automater back** below the orchestrator
(`herdr pane move <pane> --tab <our tab> --target-pane <orchestrator> --split down --ratio 0.5 --no-focus`; the
temporary tab disappears when it empties) before any agent is started: the automater is out of our tab for a few
herdr calls only. A move counts only if herdr answers `changed: true` (a refused move, `changed: false`
with a reason such as `same_tab`, exits 0). It is parked only in the one arrangement where the result is known:
our tab holds exactly the orchestrator and the automater, directly below; any other arrangement (a third pane,
the automater beside the orchestrator, an unreadable layout) is a logged WARN and the automater stays where it is,
the worker columns being split off the orchestrator next to it. If parking fails, nothing was moved (a failed
move that did move it is detected and counts as parked). Putting it back is retried
(`AUTOMATER_RESTORE_ATTEMPTS`), and it also runs first in the `EXIT` trap, so any failure of the script
(a failed split, a failed agent start) returns the automater to our tab before the trap closes the panes the run
created. If it still cannot be put back it stays in its own temporary tab, and the log has an `ERROR` line with
the `herdr pane move` command that fixes it; it is never closed.

Without an automater in our tab (none, one in another tab, or a failed or ambiguous lookup) the root split is
the same right split and the worker columns stand next to a full-height orchestrator. If coder2, coder3, coder4,
reviewer2 or reviewer3 is left out (below), the lanes present keep their order. The trees by lane (`O` the orchestrator
column, which is orchestrator over automater when the automater is there; `a/b` is a column of `a` over `b`):

| lanes present | columns | root split (O's share) | tree |
|---|---|---|---|
| coder, reviewer | 1 | `0.5` | O \| coder/reviewer |
| + coder2 only (reviewer2 off) | 2 | `0.3333` | O \| (coder/reviewer \| coder2) |
| + reviewer2 only (coder2 off) | 2 | `0.3333` | O \| (coder/reviewer \| reviewer2) |
| + coder2, reviewer2 | 2 | `0.3333` | O \| (coder/reviewer \| coder2/reviewer2) |
| + coder3, reviewer3 as well (the default team) | 3 | `0.25` | O \| (coder/reviewer \| (coder2/reviewer2 \| coder3/reviewer3)) |
| + coder4 (retired) | 4 | `0.2` | O \| (... \| coder4), alone, full height |

After the splits the script reads `herdr pane layout` and fixes any split whose stored ratio is off its expected
one (beyond a small tolerance) with `herdr pane resize`; a failed fix is a logged WARN, never fatal. The expected
ratio follows from where a split sits, keyed by the split's direction and its origin (the top-left pane): a down
split is `0.5`; the right split whose origin is the orchestrator holds 1 of C+1, the one whose origin is the top pane
of worker column j (from 0) holds 1 of C-j. Only splits made of our own panes (the orchestrator, the workers, and the automater
when it sat alone below us) are judged: a split that also holds another pane of the tab (the automater beside us, a
third pane) is the user's and is left alone. Measured on herdr
(2026-10-02): `--ratio` is the share of the *existing* pane (the first child); `pane resize --amount` is a
**delta of the split's own ratio**, not an absolute value (`--direction down --amount 0.1` took 0.5 to 0.6, `up
0.2` took 0.7 back to 0.5); resize acts on the nearest enclosing split along the direction's axis; `--tab-label`
is accepted only with `--new-workspace`, `--label` names a new tab.

**coder2.** It is created like the coder, with `MML_ROLE=coder` in its pane env, started with `--cwd`
the worktree, `-n "MML Coder 2" --remote-control "MML Coder 2"`, and recorded in the state file under the role
`mml-coder2`. The script never creates the worktree. `MML_CODER2_DIR` names it (default `$HOME/MML1-decomp`),
`MML_CODER2=0` leaves coder2 out (its pane, if the user has one, is then not touched either). If the directory
is missing, is not a worktree of this repository (same git common dir, and its own top level), is on another
branch than `decomp` or is the orchestrator's own checkout, the run logs a WARN and builds the team without
coder2. A coder2 that fails to start or to take its brief is a WARN too: the team is usable without it, the
run carries on, and the pane is left for the next run's orphan pass (a failure of the coder or the reviewer is fatal; coder3's, coder4's, reviewer2's and reviewer3's are WARNs like coder2's, below).
Closing coder2 by name only happens when it is part of the run, and so does the orphan pass: while coder2 is
disabled or unusable, a live pane matching its recorded `pane_id` and `terminal_id` is left open and its record
is kept in the state file for a later run (a record whose pane is gone is dropped).

**coder3.** The same mechanism as coder2, with its own names: role and agent `mml-coder3`, `-n "MML Coder 3"
--remote-control "MML Coder 3"`, worktree `MML_CODER3_DIR` (default `$HOME/MML1-lane3`), branch `lane3`,
`MML_CODER3=0` to leave it out; the same worktree checks, WARNs (the team is then built without coder3, and coder2
is unaffected), non-fatal start and brief, close-by-name and orphan-pass rules. It is briefed with the "Coder brief"
and "Coder 3 brief" sections. Its lane is the PC port (`docs/pc-port.md`), not decompilation. A pane made by hand
before the script knew coder3 has no record in the state file, but it is found by its agent name and closed with
the other workers at the next run.

**coder4.** The same mechanism again: role and agent `mml-coder4`, `-n "MML Coder 4" --remote-control "MML Coder 4"`,
worktree `MML_CODER4_DIR` (default `$HOME/MML1-lane4`), branch `lane4`, `MML_CODER4=0` to leave it out; the same
worktree checks and WARNs (the team is then built without coder4, the others are unaffected), non-fatal start and
brief, close-by-name and orphan-pass rules. It is briefed with the "Coder brief" and "Coder 4 brief" sections.

**reviewer2.** Started like the reviewer (Codex with the same flags, the self-update retry, the stale-name handling,
`/rename MML Reviewer 2`, the "Reviewer brief"; all of "Orphan pane cleanup" below holds for it, the helpers
act on whichever reviewer is selected), role and agent `mml-reviewer2`, `MML_REVIEWER2=0` to leave it out (its
pane, if the user has one, is then not touched either, and the record is kept). It has no worktree. Unlike the
reviewer its failure is not fatal: bringing it up runs in a subshell, a start, `/rename` or brief that fails is a
WARN (`WARN: mml-reviewer2: ... (non-fatal)`; this includes a `/rename` after which the session title does not read `MML Reviewer 2`: the script reads `herdr agent get` → `terminal_title_stripped` back (`MML Reviewer 2 | <directory>`), sends `/rename` again up to 3 times with 5 reads each, and only then gives up; the reviewer's own `/rename` is not read back: its title is cosmetic, it has run unverified since 2026-10-01, and a new fatal condition on the required reviewer's path is not worth it), the closing `EXIT` trap does not run for it, and its pane stays
recorded for the next run's orphan pass.

**reviewer3.** Exactly like reviewer2, with its own names: role and agent `mml-reviewer3`, `/rename MML Reviewer 3` (the title
read back like reviewer2's), `MML_REVIEWER3=0` to leave it out (its pane is then not touched, and its record is kept), a
failure is a WARN (`WARN: mml-reviewer3 could not be brought up (non-fatal)`). It is closed and recreated fresh on every run, by
name and through the state file, so a pane left over from a previous run never survives a `/clear` of the orchestrator.

**Test seam.** `MML_TEAM_PREFIX` (default `mml`) is the prefix of every agent name the script looks up, closes
and creates; `tests/test_team_sh.py` and any throwaway-workspace run use another prefix so they can never find
the live team by name. The state file, lock and log are per prefix too (`$CACHE_DIR/<prefix>-team.panes`,
`.lock`, `.log`; the default prefix keeps `mml-team.*`), so a prefixed run neither closes nor rewrites the live
team's recorded panes. `should_run()` still refuses the real `mml-coder*` / `mml-reviewer*` names, and the real `mml-automater`
is never closed, whatever the prefix. `MML_TEAM_TITLE_SLEEP` (default 1) is the seconds between the title reads after reviewer2's and reviewer3's `/rename`; the tests set it to 0.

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

1. Orchestrator gives a coder (`mml-coder`, `mml-coder2` for work in the `decomp` worktree, `mml-coder3` for PC-port work in the `lane3` worktree, or `mml-coder4` for matching work in the `lane4` worktree) one task, naming the report path with a fresh attempt number (e.g.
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
resume`. Pane names (`mml-orchestrator`, `mml-coder`, `mml-coder2`, `mml-coder3`, `mml-coder4`, `mml-reviewer`, `mml-reviewer2`, `mml-reviewer3`, `mml-automater`) survive a restart (the automater's can be lost: `team.sh` then renames an unnamed pane titled `MML Automater` in our tab); per-pane env
set with `pane split --env` (`MML_ROLE`) does not. Inside Codex this is worse than a simple loss: the
env a worker sees belongs to whichever Codex process started the shared `app-server` daemon, which
may be a pane from a different project entirely. So `MML_ROLE` is only ever a fast-path hint, never
load-bearing: `tools/team.sh`'s `should_run()` checks our own pane's Herdr agent name
(`herdr agent get "$HERDR_PANE_ID"` → `.result.agent.name`) and refuses to act as orchestrator from a
pane named `mml-coder*`, `mml-reviewer*` (so a future coder5 or reviewer4 is covered) or `mml-automater` (the automater's `MML_TEAM=0` is lost the same way), or if that lookup itself fails — ambiguity must block, not
default through, since acting as orchestrator from a worker pane is destructive (it closes and
recreates the whole team).

**coder2 and the hook.** A Claude started in the worktree has `$CLAUDE_PROJECT_DIR` = the worktree, so its
`SessionStart` hook (`bash "$CLAUDE_PROJECT_DIR/tools/team.sh" --background`, from the worktree's own
`.claude/settings.json`) runs **the worktree's copy** of `tools/team.sh`, i.e. whatever the `decomp` branch has.
The hook fires at `startup` and at `/clear` (the orchestrator `/clear`s coder2 before every task), not on a
`--resume`. Until `decomp` is rebased onto a master that has the `mml-coder2` refusal, that copy refuses coder2
only through the `MML_ROLE=coder` env hint, which a Herdr restart drops; a `/clear` in a restored coder2 pane
would then run the old script as an orchestrator (it closes `mml-coder` and `mml-reviewer` and rebuilds around the
wrong pane). So rebase `decomp` (or copy `tools/team.sh` into it) as soon as this change is committed, and after
a Herdr restart check coder2's pane env before its next `/clear`. Once the branch has the new script, the pane
name `mml-coder2` is what protects it, restart or not.

The same holds for **coder3** and the `lane3` branch: its worktree's copy of `tools/team.sh` is whatever `lane3` has,
so keep `lane3` rebased onto a master that has the `mml-coder3` refusal; until then a `/clear` in a coder3 pane whose
`MML_ROLE=coder` hint was lost to a Herdr restart would run the old script as an orchestrator. And for **coder4** and
`lane4`: keep `lane4` rebased onto a master that has the `mml-coder4` and `mml-reviewer2` refusal.

## Orphan pane cleanup

Step 2's name-based close only finds a worker pane if `herdr agent list` still knows its agent
name. If a worker's agent process exits on its own (e.g. Codex self-updating and quitting) before
`tools/team.sh` next runs, the pane survives as a nameless bare shell that the name-based pass
can't see, and every later run adds a new worker pane beside it. To catch that, `tools/team.sh`
records `role pane_id terminal_id` for every pane it creates in
`${XDG_CACHE_HOME:-$HOME/.cache}/mml-team.panes` (`<prefix>-team.panes` under another `MML_TEAM_PREFIX`), and on the next run closes any live pane whose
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
authority). If that clear answers `agent_not_found` (the dead registration was dropped between the check and the
clear, seen on 2026-10-06), a fresh strictly parsed `herdr agent list` decides: nobody holds the name means it is
already free and the next attempt starts; still held by our own pane means the clear is retried on the next
attempt (bounded); held by another pane, or an unusable list, dies. A name held by any other pane, a failed lookup, or any other error, from either the start itself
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
created. The coder (and coder2, coder3, coder4) start and brief have no such retry: nothing observed shows Claude Code exiting under us
(the 2026-10-01 coder started and was briefed normally), so there is no evidence of a herdr error code
that would tell such an exit from a real failure. Add one only if it is ever seen. Each retry is logged.

Only one `tools/team.sh` may build the team at a time: right after the `--background` fork (or
immediately, for a direct foreground run), it takes a non-blocking `flock` on
`${XDG_CACHE_HOME:-$HOME/.cache}/mml-team.lock`. A second run that finds the lock already held
(e.g. a rapid `/clear` firing the `SessionStart` hook more than once) logs and exits 0 rather than
racing the first to close and recreate the same panes.

**Parking the automater.** The way back (the orchestrator's tab) is recorded *before* the `pane move --new-tab`
is requested, and cleared only once the automater is positively home: by a confirmed move back, or by a lookup
(`agent get mml-automater`, then `pane get` of that pane, `AUTOMATER_LOOKUPS` tries) showing it in that tab. Every
candidate pane, from the registry or the saved pane id, must also carry the `terminal_id` captured before the
park (a pane id can be reused after a Herdr restart): a pane with another terminal is never moved and never
counted as the automater, and if the original terminal cannot be located the restoration is given up with an
`ERROR` and the recovery command. A
move whose answer is an error is reconciled the same way: still in our tab clears the record, elsewhere or
unknown keeps it for the restoration. `restore_automater` makes `AUTOMATER_RESTORE_ATTEMPTS` attempts, each
needing a fresh successful terminal-identity lookup first (an unconfirmed identity moves nothing), looks once more, and otherwise logs an `ERROR` with the `herdr pane
move` command to run (worded "may be STILL PARKED" when its location could not be confirmed). It also runs from
the `EXIT` trap, which `SIGTERM`, `SIGINT` and `SIGHUP` now reach (exit 143/130/129), so an interrupt during
the move still puts the automater back.

## Coder brief

Follow `CLAUDE.md` strictly. Tasks arrive from the orchestrator in this pane, naming a report path
under `.team/` with a per-attempt number (e.g. `.team/foo-r1-report.md`; a fix round gets its own new
number, e.g. `.team/foo-r2-report.md` — never reuse the previous attempt's path). For each task: make
the change, run any relevant checks, and leave it **uncommitted** unless the task explicitly says to
commit. Write the exact report file the task named, ending with a line `STATUS: DONE` (files changed,
what you verified, anything uncertain) or `STATUS: BLOCKED` (the question). Never push. Then, as your
last action, reply in this pane with the report path and one line so the orchestrator can see it
without opening the file.

To wait for your own long job, start it with `run_in_background` and let its completion wake you. Never
wait with `until ! pgrep -f NAME` (the loop's own command line contains NAME, so it never ends: a coder
sat idle for 2.5 hours this way on 2026-10-11); if you must poll, use `pgrep -x` or a PID (`kill -0 $PID`).

## Coder 2 brief

Read after the Coder brief (the same rules apply; this section only changes where things are). You work
**only** in your own git worktree, `~/MML1-decomp`, on branch `decomp`; never touch `master` and never push.
The orchestrator's tasks name **absolute** report paths under `/home/chris/MML1/.team/`
(e.g. `/home/chris/MML1/.team/foo-r1-report.md`): write the report there, not under the worktree's own
`.team/`. Commit on `decomp` when (and only when) a task says so, following CLAUDE.md's commit rules, with
`make check` green before each commit. Reply in this pane as the Coder brief says.

## Coder 3 brief

Read after the Coder brief (the same rules apply; this section only changes where things are). You work
**only** in your own git worktree, `~/MML1-lane3`, on branch `lane3`; never touch `master` and never push.
Your lane is the PC port (`docs/pc-port.md`, `docs/PLAN.md` M6/M7), not decompilation. The orchestrator's tasks
name **absolute** report paths under `/home/chris/MML1/.team/` (e.g. `/home/chris/MML1/.team/foo-r1-report.md`):
write the report there, not under the worktree's own `.team/`. Commit on `lane3` when (and only when) a task
says so, following CLAUDE.md's commit rules, with `make check` green before each commit. Reply in this pane as the
Coder brief says.

## Coder 4 brief

Read after the Coder brief (the same rules apply; this section only changes where things are). You work
**only** in your own git worktree, `~/MML1-lane4`, on branch `lane4`; never touch `master` and never push.
Your lane converts main's functions to byte-matching C, easiest first (the rules are in the task briefs; the
per-function loop is in `CLAUDE.md`). The orchestrator's tasks
name **absolute** report paths under `/home/chris/MML1/.team/` (e.g. `/home/chris/MML1/.team/foo-r1-report.md`):
write the report there, not under the worktree's own `.team/`. Commit on `lane4` when (and only when) a task
says so, following CLAUDE.md's commit rules, with `make check` green before each commit. Reply in this pane as the
Coder brief says.

## Reviewer brief

Read `CLAUDE.md` and `docs/legal.md` first. Review the diff the orchestrator points you to. Report
only actionable findings, most severe first, each with a `file:line`, the problem, and a concrete
fix. Write them to the exact review path the orchestrator named under `.team/` (per-attempt number
included, e.g. `.team/foo-r1-review.md`) — your only write, anywhere — ending with a line
`VERDICT: APPROVE` or `VERDICT: CHANGES REQUESTED`. Do not edit any other file, commit, or run
destructive commands. As your last action, reply in this pane with the review path and one line.
