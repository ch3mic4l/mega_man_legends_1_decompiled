# Agent team (Herdr)

## Current setup (moved from CLAUDE.md, 2026-10-10; it overrides older text below where they differ)

Orchestrator recipes and numbered lessons (hand merge, fix rounds, queue lessons), read on demand: [orch-recipes](orch-recipes.md);
handoff shape: [orch-handoff-template](orch-handoff-template.md); status digest: `tools/orch/status.py`.

**The team as of 2026-11-27 (m7-teamdocs1; this block overrides the per-pane text below where they differ).**
- **Branches (2026-12-21).** `mml1-2.0` is the integration branch, pushed after each green gate, never forced (user 2026-12-20, FOUND-Q2).
  `mml1-1.0` is frozen since 1.0.1: only outside pull requests go in and are then merged into 2.0 on demand (FOUND-Q3); merges go 1.0 -> 2.0
  only. Read "master" below, where it means the branch lanes merge, as `mml1-2.0`.
- **One shared queue (user 2026-11-26 20:40, `.team/orch/speedup-2026-11-26.md` item 11).** A task names the **coder type** it needs (Opus,
  Codex Sol, Neon: `servbot add --model`), not a lane, and any free coder of that type takes the next one by priority. A "lane" only names a
  worktree and its branch; no lane has a task type (no "naming lane", "release lane", "PC-port lane" and the like). A task is bound to one lane
  (`--lane`) only for a technical reason, and its brief says which: it builds on that lane's unmerged commits (a fix round, a follow-up of an
  unmerged task), or it needs files that exist in that worktree only (gitignored play data, cards, recordings, permuter results). Briefs are
  written for whoever takes them ("your pane's worktree and branch", Step 0 merges master first). **Queue depth:** for each coder type, keep at
  least one more ready task than there are coders of that type running. Claims (`docs/claims.md`), `tools/branchclash.py` and one open tip
  per lane stay as they are. The flow report's idle alert follows coders (`coder_idle_minutes`: a coder pane free while a ready task of its
  model waits), not lanes.
- **Coders (worktree, branch).** mml-coder (`~/MML1-farmhits`, `farmhits`, lane `lane1`), mml-coder2 (`~/MML1-decomp`, `decomp`), mml-coder3
  (`~/MML1-lane3`, `lane3`), mml-coder4 (`~/MML1-lane4`, `lane4`, in the "MML Lane 5" tab), mml-coder5 (`~/MML1-swfix`, `swfix`, tab "MML Lane 5")
  and mml-coder6 (`~/MML1-lane6`, `lane6`, tab "MML Lane 6", with its reviewer mml-reviewer6 beside it).
  Lanes 7–9 (updated 2026-12-11) start by hand. Their panes are mml-coder7 (`~/MML1-lane7`, `lane7`), mml-coder8 (`~/MML1-lane8`, `lane8`) and mml-coder9 (`~/MML1-lane9`, `lane9`,
  tab "MML Lane 9"). `team.sh` does not start lanes 7–9. Each pane's model and `enabled` for
  today are in the untracked overlays `~/MML1/config/local/servbot.local.yaml` and `config/local/team-profiles.local.yaml` (gitignored,
  m7-cfgsplit1): the tracked `config/servbot.yaml` and `config/team-profiles.yaml` hold the schema and defaults and name their overlay with
  `overlay:`; Servbot, `tools/team_profile.py` and `tools/flowreport.py` lay it on top (mappings merge key by key, other values replace; a
  missing overlay = the tracked defaults). `tools/cfgoverlay.py show FILE` prints the effective config, `set-pane FILE PANE model=M enabled=false`
  edits one pane line of the overlay (comments kept). Edit only the overlays for a day's choices, so master's tree stays clean.
  The Servbot overlay allows only the top-level keys `panes`, `prompt_extra`, `tips` and `pre_review`; the latter three
  hold orchestrator overrides. Other top-level keys are rejected by the overlay rule's test.
  The Servbot overlay's pane `agent` key records overrides such as hand-started `mml-reviewer2` running Claude Opus 5.5 medium under `agy`.
- **Opus agents run Claude Opus 5.6 (user 2026-12-21),** `claude-opus-5-6` behind the `opus` alias; only mml-coder3 under `agy` stays on
  `claude-opus-5-5` (agy offers no 5.6 yet).
- **The Astra lanes run GPT-6.3 Astra medium** (mml-coder7/8; user 2026-12-11, medium since 12-19): `gpt-6.3-astra`, profile
  `lean.astra63_medium`. The models and both profiles are tracked in `config/servbot.yaml` and `config/team-profiles.yaml`
  (m7-opuscfg20a), so the overlays name only each day's pane picks.
- **mml-coder4 alternates (user 2026-11-26, speedup item 3):** Claude Opus 5.6 (medium) while Gemini 4 Neon's daily allowance is used up, agy
  Gemini 4 Neon (medium) otherwise. Only the orchestrator switches it, and only between tasks: `.team/orch/lane4-switch.sh opus|neon` (it
  refuses while a lane4 task runs or is parked; sets the pane model in the overlay `config/local/servbot.local.yaml` (`tools/cfgoverlay.py set-pane`), restarts `servbot-dispatch`, restarts the
  pane's agent). A team rebuild starts it as Claude; Neon comes back only through the script. The separate `mml-neon` pane is closed (11-25).
- **Reviews are cross-provider** (Servbot `cross_provider_reviews`): Sol work is reviewed by Opus reviewers, Opus and Neon work by Codex.
  **Neon never reviews** (user 2026-11-26). Until Mon 11-30 13:00 four reviewers run (speedup item 8): mml-reviewer and mml-reviewer2 (Opus)
  and mml-reviewer5 and mml-reviewer6 (Codex); mml-reviewer3 and mml-reviewer4 are closed (`enabled: false`).
- **Review lint (Servbot `review_lint`, `config/servbot.yaml`):** when the dispatcher gives out a review it starts the reviewed
  task's report lint (`tools/mjs/reportlint_job.py`) in a detached process and sends the review at once (Servbot branch
  `m7-lintasync1`; before it the submit's push to the MJS mirror, 2.5-14 min, held every dispatch). The prompt names the output
  file `<Servbot data dir>/reviewlint/<review>.txt`; it gets `exit:` and `job:` lines when the submit ends, or an `MJS GAP:` line
  when it gives no job id (the reviewer then runs the lint as its brief says). `servbot show REVIEW` prints the state.
- **Review range-lint batch (Servbot `review_rangelint`, m7-revlintbatch1, RETRO1216-Q1 (a)):** since m7-retrotool34 (retro 2026-12-18 #3)
  on the dispatcher's first pass after the coder's `servbot done` (a review waits, the pre-review check passed; else at review dispatch), detached, the
  dispatcher runs `tools/mjs/revlint_job.py`: ONE MJS job (key `mml-revlint-<review>-<HEAD sha>`) runs the Lean-reviews range lints
  over the report's review range, and the script collects them into `<Servbot data dir>/reviewlint/<review>.rangelint.txt` (PENDING
  with the job id while it runs, then per lint its exit code and last lines; `MJS GAP:` lines for a failed submit, a job that ended
  failed/lost/cancelled, a wait timeout or a missing lint). The reviewer reads the file (the reviewer sandbox cannot fetch MJS logs);
  `servbot show REVIEW` prints a `reviewrangelint` line. While the file is PENDING the review prompt names ONE waiter on its job
  (`review_rangelint_wait` in `config/servbot.yaml`: `mjswake.py --out /dev/null JOB`, `docs/lane-rules.md` "Lean reviews"), not the old `tail --pid` wait; no job id or no result after it is an
  MJS GAP for the reviewer. Coders still run their own lints. A collector killed by a dispatcher restart or a
  reboot is re-adopted when the dispatcher starts (m7-revlintcollect1): the same job is collected (no second submit) within the 5400 s from the first start.
- **Farm retired (user 2026-12-01):** `make pc-test` / `make pc-san-test` and every other heavy or long job run in MJS (C20; MJS
  decides placement, no local fallback); only the `mjswake.py` waiter uses `servbot job launch --kind local`. `make check` and
  `make pc-check` stay in the lane's own tree.
- **Usage schedule (user 2026-11-26 about 20:05, speedup item 7):** mml-coder (lane1) and mml-coder5 (swfix) are paused until the Claude
  reset, Mon 2026-11-30 13:00; then the team is re-planned (by the item's plan: four Opus coders and one Sol until the Codex reset Thu 12-03
  07:00).

**Workers read `docs/lane-rules.md`, not this file** (user 2026-10-24, lower token use): the dispatch prompt names its "Coder rules" or
"Reviewer rules" section, and briefs cite it instead of the sections below. A rule change goes into both. Since 2026-11-27 (m7-rulesplit1)
"Coder rules" sends each task type to its sheet (index `docs/lane-rules-functions.md`): `docs/lane-rules-promotion.md` (refused forms,
MATCHING rulings, FAKEMATCH, functests, lints), `docs/lane-rules-naming.md` (naming pass, ruling 23, stale claims) and
`docs/lane-rules-route.md` (routes, state identity, PC timing), so a decompiling, matching or naming brief names its sheet in its first
line. Each rule is one tagged line; its reason and full old wording are in `docs/lane-rules-history.md`, which tasks do not read.

**Model profiles (user 2026-10-29).** `config/team-profiles.yaml` records each pane group's agent, model and effort
for four setups, and `active:` names the one the team runs: **mixed** (user 2026-11-10, active: mml-coder, mml-coder3 and
mml-coder4 Codex `gpt-6.1-sol` high, the other coders Claude Opus 5.5 high; mml-reviewer and mml-reviewer2 Claude Opus 5.5 high
for the Sol lanes, mml-reviewer3..6 Codex `gpt-6.1-sol` medium; each `per_pane` entry names a `profile.group`), **opus** (user
2026-11-01: all six coders Claude Opus 5.5 high, reviewers Codex `gpt-6.1-sol` medium), **classic** (coders Claude Sonnet 5.5
high, coder5/6 Claude Opus 5.5 high, reviewers Codex `gpt-6.1-sol` medium) and **cross** (every coder Codex `gpt-6.1-sol` high,
reviewers Claude Opus 5.5 high; Servbot's `cross_provider_reviews` keeps every review on the other provider).
**`tools/team.sh` heals, it does not rebuild (m7-teamheal1, after 2026-12-02 15:46, when one nameless pane made it close every
worker and kill four tasks).** Each run (the `SessionStart` hook too) keeps every role whose agent holds its name, wherever its pane
is, and renames back an agent that runs in its recorded pane but lost its Herdr name (as `session_cycle.py` restores the
orchestrator's); only missing roles are built, each split off its live partner (the layout may come out uneven; it is not
equalised), started and briefed. A live pane is closed only under `MML_TEAM_REBUILD=1`. A Codex start blocked by its update dialog
gets Esc (skip this time; "Update now" is the user's `npm install -g`) and one readiness wait; another blocker stays a WARN. The log
(`~/.cache/mml-team.log`) names each healed role and why.
**How `tools/team.sh` picks per pane (m7-teammix1).** It reads `$CWD/config/team-profiles.yaml` with the overlay it names
(`~/MML1/config/local/team-profiles.local.yaml`, today's `active` and per-pane picks; `MML_TEAM_PROFILES` names another file) through `tools/team_profile.py` (`.venv/bin/python`; `--show` prints what it
resolves) and starts every coder and reviewer with its own pane's agent, model, effort and flags under the **active** profile: a
Claude pane `--model M --effort E -n TITLE --remote-control TITLE` plus the profile's `extra_flags` (m7-tokstartu1: e.g. a
reviewer group's `--disallowedTools=...`, since the Claude reviewers share `~/MML1` with the orchestrator); a Codex pane
`-m M -c model_reasoning_effort=E -c model_auto_compact_token_limit=N` plus the profile's `extra_flags` (a Codex coder's
sandbox `writable_roots` with `~` made absolute), then `/rename TITLE` (Codex has no `-n`; the reviewers' bounded self-update restarts cover a Codex coder too).
`MML_CODER_MODEL` (Claude coders 1–4), `MML_CODER5_MODEL` / `MML_CODER6_MODEL` (a Claude coder5 / coder6) and
`MML_REVIEWER_MODEL` / `MML_REVIEWER_EFFORT` (a Codex reviewer) still override the panes that run the agent they were made for. No
profile file is a note, an unusable one (bad YAML, unknown `active:`, a pane with no entry) a WARN: either way the built-in lines
(profile opus) start the team. mml-coder works in `~/MML1-farmhits` (branch `farmhits`, `MML_CODER_DIR`; Servbot does not dispatch
to it in `~/MML1`) and reads this file by absolute path; without that worktree it starts in `~/MML1` (a WARN unless it is simply
missing). To switch: set `active:` (or a `per_pane` entry) in the overlay `~/MML1/config/local/team-profiles.local.yaml`, set the pane
models in `config/local/servbot.local.yaml` to match, re-register the queue (`servbot queue add mml --config config/servbot.yaml --replace`), restart
the dispatcher, and restart each pane after its current task (or let the next session cycle rebuild the team). `team.sh` itself
no longer changes for a switch. The text below describes the classic profile (read each pane's agent from the active profile).

Inside Herdr, these roles share this repo: **mml-orchestrator** (you, talking to the user and
delegating), **mml-coder** (Claude Sonnet 5.5, high effort — implements), **mml-coder2** (same model and
flags, works in the git worktree `~/MML1-decomp` on branch `decomp`, managed by the orchestrator; if that
worktree is missing or not on `decomp` the team is built without it, `MML_CODER2=0` also leaves it out),
**mml-coder3** (same again, works in the git worktree `~/MML1-lane3` on branch `lane3`; the same
rules, `MML_CODER3=0`/`MML_CODER3_DIR`), **mml-reviewer** (Codex
`gpt-6.1-sol`, medium effort since 2026-10-26 (user, after the Terra test; low 2026-10-24..26) — reviews for all the coders, never edits or commits), **mml-reviewer2** (a second Codex reviewer
started the same way, `/rename MML Reviewer 2`; `MML_REVIEWER2=0`; its failure is not fatal to the team) and **mml-reviewer3**
(a third, `/rename MML Reviewer 3`, the same way; `MML_REVIEWER3=0`; its failure is not fatal either). The three reviewers share the
reviews (the Haiku swarm's patches make many). **mml-coder4** (lane 4, `~/MML1-lane4`, branch `lane4`; same model and flags as
coder2) was retired 2026-10-09 and **revived by the user on 2026-10-23** as an extra coding lane whose heavy runs (full pc-test,
pc-san-test, mutants) now run in MJS (farm retired, user 2026-12-01; no local fallback); the user's `.claude/settings.local.json`
sets `MML_CODER4=1`. **Its pane is in the Lane 5 tab (user 2026-10-23), below coder5**, not in the main grid; the shared reviewers review it.
**Lane 5 (user 2026-10-19) lives in a second tab** of the orchestrator's workspace, labelled `MML Lane 5`, and `team.sh` builds it:
**mml-coder5** (same model and flags as the other coders, `-n "MML Coder 5"`; works in the git worktree `~/MML1-swfix` on branch
`swfix`, `MML_CODER5=0` / `MML_CODER5_DIR`), **mml-coder4** below it (the
`~/MML1-lane4` worktree, `MML_CODER4=0` / `MML_CODER4_DIR`), **mml-reviewer4** and **mml-reviewer5**
(Codex, started and renamed like the other reviewers, `/rename MML Reviewer 4` / `5`, `MML_REVIEWER4=0` / `MML_REVIEWER5=0`).
```
 tab "MML Lane 5":  coder5 | reviewer4
                    -------|----------
                    coder4 | reviewer5
```
All three splits are `0.5` (the right split is made first, full height; then the two down splits). A missing member leaves its partner alone in
its column, full height: with no coder5, coder4 takes coder5's place (left, full height); with only coder4 enabled (no coder5, no
reviewer4/5) the tab is made for coder4 alone. Every lane-5 failure (the worktree, the tab, a split, a start, a brief), coder4's included, is a WARN, never fatal: the main team comes
up without lane 5. Work reaches these panes through the shared queue like every other pane (by coder type; reviews by any reviewer of the
other provider); "Lane 5" under "Older overview" has the mechanism.
**Lane 6 (user 2026-10-23) lives in a third tab**, `MML Lane 6`, built by `team.sh` after lane 5's in the same way:
**mml-coder6** (Claude Opus 5.6, `-n "MML Coder 6"`; the git worktree `~/MML1-lane6` on branch `lane6`;
`MML_CODER6=0` / `MML_CODER6_DIR` / `MML_CODER6_MODEL`) on the left and **mml-reviewer6** (Codex, `/rename MML Reviewer 6`, `MML_REVIEWER6=0`) on
the right, one split of `0.5`; a missing member leaves its partner alone in the tab; every lane-6 failure is a WARN that drops lane 6 alone (lane 5 and the
main team come up regardless). Work for it goes through the work queue below.
**The Neon lane (user 2026-11-24 22:22): its pane is closed since 2026-11-25 11:33 (mml-coder4 runs Neon instead, see the block above);** the text
below is how it ran. **mml-neon** (the Antigravity CLI `agy`, Gemini 4 Neon medium;
lane `neon`, the git worktree `~/MML1-neon` on branch `neon`) sits in the `MML Lane 6` tab. It is started **by hand**, not by `tools/team.sh`, so a
team rebuild leaves it alone: `herdr agent start mml-neon --kind agy --pane P -- agy --settings FILE`, where FILE trusts the worktree
(`trustedWorkspaces`) and holds the `permissions.allow` list (an untrusted folder shows a trust chooser that nothing answers). Servbot drives it as agent
kind `agy` (`/clear`, accepting a changed screen matching `agy.fresh_screen` directly or pressing Enter once if the slash menu opens; the queue config's `agy.fresh_screen` is the only reset evidence; reaped by its report's `STATUS:`
line). `neon` is in `tools/branchclash.py` `OPEN_BRANCHES` and in `tools/reportlint.py`'s lane names (m7-agykind1 r1).
A `SessionStart` hook runs
`tools/team.sh --background` on startup and `/clear`, which (re)creates fresh coder/coder2/coder3/reviewer/reviewer2/reviewer3 panes
and lane 5's tab (coder5/coder4/reviewer4/reviewer5) automatically; set `MML_TEAM=0` to skip it, or run `tools/team.sh` by hand to restart the team. It
logs to `${XDG_CACHE_HOME:-$HOME/.cache}/mml-team.log`. Launch the orchestrator with
`claude -n "MML Orchestrator"`; `/rc` comes for free from the user-level `remoteControlAtStartup`
setting (project settings only honor `false`, so this is set in `~/.claude/settings.json`, not here).
The hand-launched `mml-automater` is **retired** (2026-10-17): `tools/session_cycle.py` does what it did (see
"Session cycle" below), and `tools/team.sh` no longer parks, renames or moves it. A pane still named `mml-automater`
or titled `MML Automater` is never closed, and `team.sh` logs a WARN for it; close it by hand once the cycle is verified.
The layout (user decisions 2026-10-09 and 2026-10-17) is a grid of equal panes, all in one tab: the orchestrator
alone in the left column at full height, then one column per lane numbered left to right, each coder with its reviewer
directly below:
```
             | coder    | coder2    | coder3
orchestrator |----------|-----------|----------
             | reviewer | reviewer2 | reviewer3
```
`tools/team.sh` builds exactly this (a lane with a missing member leaves the other alone in its column, full height; coder4 is
not in this grid: it is in lane 5's tab, below) and closes and recreates reviewer3 with the others.
Fallback, if a pane ends up out of place anyway (a
run that failed partway, a pane made by hand): move a pane from another tab with `herdr pane move <pane> --tab <tab> --split down --target-pane <pane above>`
(a move within the same tab is refused; park the pane in a new tab first), then `herdr pane swap --source-pane A --target-pane B` into place;
a reviewer3 made by hand needs `/new`, `/rename MML Reviewer 3` and the "Reviewer brief" prompt.
The hook can't set the session name or `/rc` itself, which is why the orchestrator is launched by
hand. As orchestrator: queue every coding task by coder type through Servbot (absolute report paths; a lane only for a technical reason) and
every diff for a review by the other provider before merging — see `docs/team.md` for the roles and the review loop. Build tips by picks with
`tools/orch/tippick.py` (m7-tippick1; `docs/commands/orch.md`): it picks one task's commits onto the integration branch, takes the base's `docs/claims.md`
with the task's rows at the lane tip's state, keeps both sides of an append-only conflict, checks the task's files against the lane tip, and
leaves no branch when it stops; `servbot tip add` only after it exits 0 (it prints the line, never runs it). If your own pane is named
`mml-coder`, `mml-coder2` to `mml-coder6`, `mml-neon`, `mml-reviewer`, `mml-reviewer2` to `mml-reviewer6` or `mml-automater`, or titled `MML Coder*`, `MML Reviewer*` or `MML Automater` (the authoritative check — a Herdr restart restores pane
names and titles but not per-pane env, so `MML_ROLE` is only ever a hint; see `docs/team.md`), you are not the
orchestrator: read `docs/team.md` and don't start the team.

**The user's time (m7-sluser1; session-log review 2026-12-07 item 8).** Every reply to the user ends with the open questions, each with
its default (`QID: question? Default: <rec> at HH:MM unless it is a decision gate`), or `No open questions.` A user answer is saved at
once with `tools/orch/answer.py QID "WORDS"` (LIVE LIST, dated decisions log, and the stamp that holds the session cycle for 5 min).

**Session cycle (`tools/session_cycle.py`, replaces the automater; user 2026-10-17).** At the end of a task or batch the
orchestrator writes `HANDOFF.md` itself (archiving the previous one), then, as its last tool call, runs
`.venv/bin/python tools/session_cycle.py --pane "$HERDR_PANE_ID"` and ends its turn. The script returns at once; a detached copy
(its own session, so it outlives the `/clear` and the kill of the old session's process group) then:
1. waits until the orchestrator's agent is `idle`/`done` and stays so for the settle time (10 s; any other state, or a state change between
   two polls, restarts it), so it never interrupts a turn;
2. sends `/clear` to the pane **by pane id** (the agent name may be lost on `/clear`) and checks that it took: the pane's
   `agent_session.value` changes (if herdr reports none, the screen must show a fresh session);
3. waits for the new session to be ready and idle (the `SessionStart` hook starts `team.sh --background`; the cycle does not wait for the team);
4. sends `/pickup then start the next steps from HANDOFF.md` (`--prompt` to override), checks the agent starts working, and if not clears
   the input line (`ctrl+u`) and sends it once more.
It logs every step to `${XDG_CACHE_HOME:-$HOME/.cache}/mml-cycle.log`. Guards (exit 2, nothing sent): the pane must host a `claude` agent
whose cwd is this checkout, not a worker (name or title), `HANDOFF.md` must be younger than 60 minutes, no user answer saved in the last 5 minutes
(`tools/orch/answer.py`'s stamp, checked again before the `/clear`; `--ignore-answer`), no other cycle running (lock),
`MML_ROLE` unset (set at all, even empty, refuses), and a calling pane that is a worker is refused. **Strict records (m7-cycle r5):** every herdr record the
cycle acts on goes through one parser (`parse_agent`; `parse_pane` for a calling pane without an agent). It accepts a record only with a nonempty
`pane_id` (the pinned one, once resolved: `--pane` may name the agent, but it is resolved once, confirmed by a second lookup by id, and every later record
must carry that same id), an `agent` kind string, a `name` that is a string or null/absent, a `terminal_title_stripped` string, a nonempty **absolute**
`cwd` and an `agent_session` that is absent or an object with a string or null `value`; anything else is "unknown" and refuses (before the cycle) or aborts
(`pane changed`, after nothing more is sent). **One guarded write path and a pinned terminal (m7-cycle r6):** the cycle pins the pane's `terminal_id` together
with its pane id when it resolves `--pane` (an agent answer without a terminal id gets it from a validated `pane get`; a malformed or missing id anywhere
is a refusal; the detached copy gets `--pane` and a hidden `--terminal` and refuses if the pane has another terminal). Every later record carries both. The
only code that calls `herdr agent prompt` or `agent send-keys` is `Cycle.send`: it polls the agent afresh, and sends only if it still parses for the pinned
pane **and terminal** and its name is the orchestrator's (the name seen at the start, or none or `mml-orchestrator`, because a `/clear` loses it); a terminal
replaced before the `/clear` or before the pickup prompt stops the cycle with nothing more sent (exit 1). **The whole gate at the last read (m7-cycle r7):**
`Cycle.send` takes the reference record its phase was judged from and applies the *whole* gate to its own fresh read, not identity only: ready
(`interactive_ready` true, herdr's own or settled from the screen as below, and a ready status), known activity counters, the same session, equal `state_change_seq` and `completion_seq`. Before
the `/clear` or the first pickup prompt, activity in that read (a busy agent, a fast completed turn, a new session) sends nothing and restarts the
settle. Before a retry's `ctrl+u` or second prompt, a turn found in that read (working/blocked, a counted completion, a state change) means the pickup
prompt landed (the cycle is done, no second send); a read that is neither unchanged nor a turn aborts (Failed: the prompt may or may not have landed). The worker-title prefix is `MML Coder`,
`MML Reviewer`, `MML Automater` with no word boundary, as in `team.sh` (`MML Coder2`, `MML Reviewer3` are workers too). `state_change_seq` (the counter herdr always sends) counts only as an integer; an absent or
mistyped one is "cannot tell": the session never settles (the cycle times out with nothing sent), the final gate does not pass, and a prompt that might
have started a turn is never retried. `completion_seq` is sent only once an agent has completed a turn (herdr 0.9.5), so absent is compared as it is
(absent == absent) and a present non-integer is unknown; a `null` `completion_seq` (herdr sends one while a turn runs) is absent.
**`interactive_ready` null or absent is "not reported" (m7-cycle r11).** herdr sets `interactive_ready` only for an agent it started itself (`herdr agent start`);
the orchestrator's Claude, started by a shell command, has it null or absent in every state (the first live cycle, 2026-10-18, waited on it for 68 s and sent
nothing). `true` stays ready. `false`, or a value of another type, stays "not ready", and the screen never overrules it. For a ready state (`idle`/`done`) with
it null or absent, `Cycle.poll` (so the settle before the `/clear`, the new session's readiness, `Cycle.send`'s last read and `unchanged` alike) reads the pinned
pane (`herdr agent read PANE --source visible --lines 60 --format ansi`) and `screen_prompt` accepts only Claude Code's empty input box: the screen ends in a rule
line, exactly one line starting with `❯`, a rule line (**m7-cycle r12:** a rule may carry the `/rename`d session name, `──── MML Orchestrator ─`: rule characters, one space, a title of 1-80 characters without `─`/`━`/`❯`/control characters, one space, rule characters, 20+ rule characters in all; a title that breaks this is not a rule and the screen is refused; lines ending in `\r` are read, a `\r` inside a line is refused; the `✻ Churned for ... · 2 shells` / `still running` lines above the box are not a running turn (only a spinner or tool line ending in `…` is) and `· 2 shells · ↓ to manage` is a footer), then at most 6 footer lines, **each made only of the known passive items** (**addendum, m7-cycle r12:** an allowlist, each item from a real screen: `⏵⏵ auto mode on`,
`(shift+tab to cycle)`, `N shells`/`N shell`, `↓ to manage`, `/rc`, `Ctrl+Y to paste deleted text`, **the context notice (m7-cycle r13; Claude Code draws it on its own line below the footer, right-aligned, grey)**: `N% until auto-compact` (N 0-100; seen on a real screen 2026-10-18) and, from the 2.1.302 token-warning component, `N% context used`, either followed by ` · /model <alias>`, and `Context low (N% remaining)` optionally followed by ` · Run /compact to compact & continue` or ` · /model <alias>`; any other text on that line (junk after the percentage, a `❯` line, `esc to …`) is refused; the items are separated by spaces or ` · `; another `❯` line or box below, `search prompts:`,
`no matching prompt:`, a menu or approval text, another mode line (`plan mode on` and the like: no real screen yet, so refused and logged), any unknown text: not ready);
after the `❯` nothing, or **exactly one built-in placeholder, drawn dim** (`Try "how does <filepath> work?"` from a real screen; the renderer's own list in 2.1.302 is
`fix lint errors`, `fix typecheck errors`, `how do I log an error?`, `create a util logging.py that...`, and `how does F work?`, `refactor F`, `edit F to...`, `write a test for F`
with F = `<filepath>` or a path-like word). Any other text, dim or not, is pending input (voice dictation draws its interim draft dim; a prompt suggestion is not
supported either: it cannot be told from a paused dictation draft (m7-cycle r14 review), so the orchestrator's sessions need
`"promptSuggestionEnabled": false` in their settings, or every cycle times out with nothing sent; a colour such as `38;2;2;2;2` is not dim; a dim `[Pasted ...]` is content); no footer or spinner line saying `esc to interrupt`, `Esc to cancel`,
`Enter to select`, `(y/n)` or `Foo… (2s`; only SGR escapes. A question or approval UI, a menu (`/model`:
herdr calls it `idle`), a running tool, a typed input line, an empty or unreadable read, an escape that is not styling: not ready, nothing sent. The record herdr
gave is not rewritten; a working agent costs no read. **Why it waits (m7-cycle r11):** while a settle is not met the cycle logs the reason at most every 30 s
(`not ready: interactive_ready is not reported and there is no empty input prompt on the screen (the input line holds typed text ...)`, `the agent is working`,
`state_change_seq moved; the settle restarts`, `the session id has not changed yet`), so a stuck cycle is diagnosable from `mml-cycle.log`. Options, exit codes and the rest: `docs/commands.md`.

## Older overview

*(Where this section talks about `mml-automater`, parking it or renaming it, that is retired: `tools/session_cycle.py` replaced it on 2026-10-17 and `tools/team.sh` no longer touches such a pane. "Current setup" above wins.)*

Up to eleven Herdr panes share this repo and this CLAUDE.md:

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
  briefs), managed by the orchestrator. Its pane is in the Lane 5 tab, below coder5.
- **mml-reviewer** — Codex (`gpt-6.1-sol`, medium effort since 2026-10-23). Reviews diffs for all the coders; never edits or
  commits.
- **mml-reviewer2** — a second Codex reviewer, started with the same flags and renamed `MML Reviewer 2`; it
  works in the orchestrator's checkout like the reviewer, follows the same "Reviewer brief", and takes the
  reviews the orchestrator sends it (the reviews of lane 4 and the other matching lane today).
- **mml-reviewer3** — a third Codex reviewer, the same way (`MML Reviewer 3`, `MML_REVIEWER3=0`).
- **mml-coder5**, **mml-coder4**, **mml-reviewer4**, **mml-reviewer5** — lane 5, in the tab `MML Lane 5` (below): coder5 in the worktree `~/MML1-swfix`
  (branch `swfix`) with coder4 under it (user 2026-10-23), and two more Codex reviewers (`MML Reviewer 4` / `MML Reviewer 5`, `MML_REVIEWER4=0` / `MML_REVIEWER5=0`).

Auto-compaction starts at 120k tokens (300k until 2026-10-24; lowered to cut token use, user) for the Claude sessions (orchestrator, coders: `autoCompactWindow` in `.claude/settings.json`)
and at **150k for the Codex reviewers** (`-c model_auto_compact_token_limit=150000` in `tools/team.sh`; user 2026-10-24, saving Codex
usage: every reviewer action re-sends its whole context, and a review rarely needs more).

- **mml-automater** — *retired 2026-10-17* (replaced by `tools/session_cycle.py`): it was a Claude Haiku 5.5 session the user
  launched by hand that ran the handoff, `/clear` and `/pickup` cycle. `tools/team.sh` never created, briefed or closed it, and
  now only logs a WARN for a leftover pane.

`tools/team.sh` (run automatically by the `SessionStart` hook, or by hand to restart) creates and
briefs the coder, coder2, coder3, coder4, coder5, reviewer, reviewer2, reviewer3, reviewer4 and reviewer5 panes. See "Current setup" above for how it's
wired up.

**Layout.** A grid of equal panes: the orchestrator alone in the left column at full height, then one column per lane, left to right,
each coder with its reviewer directly below (coder over reviewer, coder2 over reviewer2, coder3 over reviewer3); every column has the same width and every pane of a column the
same height (coder4 is not in the grid: it is below coder5 in lane 5's tab). A lane with only one member (coder2 left out, say) leaves it alone in its column, full height; a lane with neither
is dropped.

```
             | coder    | coder2    | coder3
orchestrator |----------|-----------|----------
             | reviewer | reviewer2 | reviewer3
```

The tree is a chain of right splits, orchestrator column | (coder column | (coder3 column | (reviewer column))), so with C worker columns
the root split gives the orchestrator column 1 of C+1 (`0.25` for three worker columns, the default team; `0.3333` for two; `0.5` for one; `0.2` for four) and the split between
worker column j (numbered from 0) and the ones after it keeps 1 of C-j for column j (`0.5` for the last two columns); every down split (the two workers of a column) is `0.5`. The orchestrator is the pane running the script and
cannot be moved, and `herdr pane split` splits only the pane it is given; alone in its column it is full height, so the root
right split is a full-height split. The coder is split right of the orchestrator (`--ratio` the orchestrator's share, `0.25` with three lanes), the top of
the next column (coder2, or reviewer2 when coder2 is out) right of the coder (the coder's share of the worker columns still to come: `0.3333` with three
columns), the top of the last column right of that one (`0.5`); then the second pane of each column down from its top
(`0.5`). With two lanes the shares are `0.3333` and `0.5`. That is the creation order (coder, coder2, coder3,
then reviewer, reviewer2, reviewer3 with the default team; the state file lists the panes in it). A leftover
`mml-automater` pane (named so, or titled `MML Automater`) is never closed, moved or renamed: it is a logged WARN, and while it stays in our tab
the columns are split off the orchestrator beside it and the layout is not tidy. If coder2, coder3,
reviewer2 or reviewer3 is left out (below), the lanes present keep their order. The trees by lane (`O` the orchestrator's column; `a/b` is a column of `a` over `b`):

| lanes present | columns | root split (O's share) | tree |
|---|---|---|---|
| coder, reviewer | 1 | `0.5` | O \| coder/reviewer |
| + coder2 only (reviewer2 off) | 2 | `0.3333` | O \| (coder/reviewer \| coder2) |
| + reviewer2 only (coder2 off) | 2 | `0.3333` | O \| (coder/reviewer \| reviewer2) |
| + coder2, reviewer2 | 2 | `0.3333` | O \| (coder/reviewer \| coder2/reviewer2) |
| + coder3, reviewer3 as well (the default team) | 3 | `0.25` | O \| (coder/reviewer \| (coder2/reviewer2 \| coder3/reviewer3)) |

After the splits the script reads `herdr pane layout` and fixes any split whose stored ratio is off its expected
one (beyond a small tolerance) with `herdr pane resize`; a failed fix is a logged WARN, never fatal. The expected
ratio follows from where a split sits, keyed by the split's direction and its origin (the top-left pane): a down
split is `0.5`; the right split whose origin is the orchestrator holds 1 of C+1, the one whose origin is the top pane
of worker column j (from 0) holds 1 of C-j. Only splits made of our own panes (the orchestrator and the workers) are judged: a split that also holds another pane of the tab (a leftover automater, a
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

**coder4.** The same mechanism again, but its pane is in lane 5's tab (below coder5, user 2026-10-23; a failure of its split, start or brief
is handled like lane 5's: a WARN, and a pane whose agent never started is closed at once): role and agent `mml-coder4`, `-n "MML Coder 4" --remote-control "MML Coder 4"`,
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

**Lane 5 (the tab `MML Lane 5`; user 2026-10-19, m7-teamlane5).** coder5, coder4 (since 2026-10-23), reviewer4 and reviewer5 are not part of the main grid: they live in a
second tab of the orchestrator's workspace, built after the main grid's layout is fixed and before any agent is started.
- **Names and switches.** role and agent `mml-coder5` (`-n "MML Coder 5" --remote-control "MML Coder 5"`, worktree `MML_CODER5_DIR`, default
  `$HOME/MML1-swfix`, branch `swfix`, `MML_CODER5=0`; the worktree checks and WARNs are coder2's: missing, not a worktree of this repository,
  wrong branch, or the orchestrator's own checkout: WARN, lane 5 is built without coder5), `mml-reviewer4` and `mml-reviewer5` (the reviewer's
  Codex args, `/rename MML Reviewer 4` / `5` read back like reviewer2's, the "Reviewer brief"; `MML_REVIEWER4=0` / `MML_REVIEWER5=0`). coder5
  is briefed with the "Coder brief" and "Coder 5 brief" sections (by absolute path to this checkout's `docs/team.md`, like coder2).
  All three are closed by agent name and through the state file like the other workers (the orphan pass and the "own pane is a worker" guard
  cover them by name and by title: `mml-coder*`, `mml-reviewer*`, `MML Coder*`, `MML Reviewer*`). coder4 (user 2026-10-23) is the fourth lane-5 worker: the
  same rules apply to it (its checks, `MML_CODER4=0`, closing by name and record, the WARNs below). With all four off no tab is made; with only coder4
  on, the tab is made for it alone.
- **Every lane-5 failure is a WARN.** The build runs in a subshell like reviewer2's bring-up (`NONFATAL_WORKER="lane 5"`: a `die` ends only the
  subshell, `WARN: lane 5: ... (non-fatal)`); the panes it made are listed in a temporary file, registered with the failure trap, and, if
  the build did not finish, closed again at once (`WARN: lane 5 could not be built (non-fatal); closing the N pane(s) it made`), so no
  stray shell or empty tab is left behind. That includes the **cleanup before the build** (r2 review P1): Step 2's close-by-name pass and the
  orphan pass treat the four lane-5 names differently from the main workers. A lane-5 pane that cannot be proven or closed, two agents holding
  a lane-5 name, an orphan whose close fails, or an enabled lane-5 orphan that cannot be proven ours (its identity lookup is unusable, or the whole pane inventory is: r3 review P2) is `WARN: lane 5: ... (non-fatal); keeping the old lane-5 panes and their records, and building
  the team without lane 5 this run` (`lane5_block`: coder4, coder5, reviewer4 and reviewer5 count as switched off from then on, the remaining lane-5
  panes are left alone and the orphan pass keeps their records); the main workers keep their fail-closed behaviour (an unprovable or unclosable
  old main worker still stops the run).
- **A lane-5 start failure closes its pane at once** (r2 review P2). A coder4 or coder5 whose agent did not start, or a reviewer4 / reviewer5 whose
  start never succeeded, has its new pane closed through the guarded close (`WARN: mml-reviewer4 did not start; closing its new pane ...`)
  and forgotten (failure-trap list, state file); its pane variables are cleared, so the completion line says `<none>` for it. The record
  stays only when that close cannot complete safely (`WARN: pane ... could not be closed safely; its record is kept for the next run`). A
  reviewer that started and then failed its `/rename` or brief keeps its pane (the agent is running). The last lane-5 pane closing takes the
  tab with it, so no lone shell tab is left. coder2/3 and reviewer2/3 are unchanged (their failed panes stay, recorded).
- **The tab.** Our workspace and tab come from a fresh strict `pane get` of our own pane; `herdr tab list --workspace W` is parsed strictly
  (`tab_id`, `workspace_id`, `label`). The tab is the one of that workspace labelled `MML Lane 5` that is not the orchestrator's own tab: none:
  it is made (`herdr tab create --workspace W --label "MML Lane 5" --cwd DIR --env MML_ROLE=... --no-focus`, the only tab write, inside
  `herdr_write` as the verb `tab-create`, addressed to our own pane like the proof it needs; the new tab's shell root pane is recorded at once
  and **becomes the first member's pane**, so no stray shell is left); one: it is reused; more than one: WARN, nothing touched. An answer
  whose tab is not the one asked for (workspace, label) is a WARN and the root pane is closed again. The new tab's identity is read from the
  answer independently of its root pane (our workspace, and not in the tab list read before the create). A root pane answer **without a
  terminal id** is read back with `pane get`; one **missing or unreadable** is recovered (r2 review P2): a strict `pane list` inventory of
  the new tab must show exactly one pane (the named one, when the answer gave an id) and pass the usual fresh identity checks (no agent, in
  that tab and workspace), and then it is used and recorded at once (`the answer of tab create gave no usable root pane; recovered it ...`).
  When even that cannot be told for certain the WARN names the tab (`the new tab T was made but its root pane could not be identified (it
  cannot be closed safely); close that tab by hand`): the one case where a shell is not tracked.
- **The tab check of every lane-5 split** (r2 review P1). A pane keeps its ids when the user moves it to another tab or workspace, so the
  split's own final `pane get` (the one proving the terminal) also compares the record's `tab_id` and `workspace_id` with the lane-5 tab and our
  workspace (`HW_WANT_TAB` / `HW_WANT_WS`, set around the call); so does the discovery check of the foreign anchor. A mismatch refuses (nothing
  written), and lane 5 is a WARN, the panes it made closed again.
- **Hand-made and earlier panes.** The old lane-5 panes are closed by Step 2 (by agent name, which is how today's hand-made panes, with no
  state record, are found) and Step 2b (by record), like every worker. **The script expects first that Herdr drops a tab with its last pane**
  (the stub's default; not yet seen live: read it in the log at the first live run), so a rerun ends with the old tab gone and one new `MML
  Lane 5` tab (`making the tab ...`). Two other lifecycles are covered by stub variants (`last_pane`): Herdr **keeps** the emptied tab (`reusing the
  tab ...` is then logged, followed by `WARN: lane 5: the tab T ("MML Lane 5") exists but holds no pane (Herdr kept it after its last pane
  closed) and no pane can be made in it: close tab T by hand`: the herdr CLI has no verb that makes a pane in a tab that has none, `pane
  split` needs a pane and `tab create` makes another tab, so the user closes it and the next run builds lane 5); or Herdr **refuses** to close
  the last pane (the P1 WARN path above for an old pane, the "record is kept" WARN for a failed-start pane). A pane of the tab that is not ours
  (a shell the user opened) is left alone and logged
  (`tab W:tN still holds N pane(s) that are not ours (...); leaving them alone`): the tab is reused, and the first such pane that hosts no agent
  is split to make room (nothing else is done to it). If every such pane hosts an agent, nothing can be split: WARN, lane 5 is not built.
- **Layout.** coder5 over coder4 on the left, reviewer4 over reviewer5 on the right: the first member takes the tab's root pane (or a split of
  the foreign pane); reviewer4 splits coder5 `right` at `0.5` (full height); reviewer5 splits reviewer4 `down` at `0.5`; coder4 splits coder5
  `down` at `0.5`. A missing member: the others keep the tab (one pane alone is full size; coder5 with one reviewer is two side by side; two
  reviewers are one over the other; with no coder5, coder4 is the left column's one pane; coder5 without coder4 is alone on the left). It is then fixed
  with `pane layout` / `pane resize` through the same `equalise_layout` as the main grid (`--pane` the tab's own pane; root split
  `1/(1+1) = 0.5` keyed by the left column's top pane as origin, down splits `0.5`; log lines are tagged `lane 5 layout:`). Only splits made of our own panes are judged.
- **Log.** `~/.cache/mml-team.log`: `making the tab "MML Lane 5" in workspace ...` or `reusing the tab ...`, `... pane (root of the new tab): ...`,
  `lane 5 layout: ...`, `WARN: lane 5: ...`, and the last line `team setup complete: ... coder4=... coder5=... reviewer4=... reviewer5=...` (`<none>` for a member that is out).

**Test seam.** `MML_TEAM_PREFIX` (default `mml`) is the prefix of every agent name the script looks up, closes
and creates; `tests/test_team_sh.py` and any throwaway-workspace run use another prefix so they can never find
the live team by name. The state file, lock and log are per prefix too (`$CACHE_DIR/<prefix>-team.panes`,
`.lock`, `.log`; the default prefix keeps `mml-team.*`), so a prefixed run neither closes nor rewrites the live
team's recorded panes. `should_run()` still refuses the real `mml-coder*` / `mml-reviewer*` names and titles, and the real `mml-automater`
(or a pane titled `MML Automater`) is never closed, whatever the prefix. `MML_TEAM_TITLE_SLEEP` (default 1) is the seconds between the title reads after reviewer2's and reviewer3's `/rename`; the tests set it to 0.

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
   Generate r1 review briefs with `tools/mkreview.sh NAME WORKTREE REVIEW_REV`. For hand-written
   briefs, run `tools/reportlint.py --review-packet BRIEF REPORT --tree WORKTREE --review-rev REVIEW_REV`
   before dispatch. Run `tools/reportlint.py --brief BRIEF` when preparing a coder brief with a retry pool.
4. Reviewer reviews the diff, writes the review file (its only write, anywhere), then replies in its
   pane with the path and one line.
5. If CHANGES REQUESTED: orchestrator gives the coder a fix task naming a new report path with the
   next attempt number (`.team/foo-r2-report.md`); go to 1 with that number.
6. On APPROVE: orchestrator (or coder, if told to) commits per CLAUDE.md's commit rules. At the merge the orchestrator writes the lane's
   `docs/claims.md` row its final state (done, merge SHA, final farm figures) in the `[docs]` commit, and `tools/claimslint.py` must pass.
   **Claims sweep** (m7-claimsarch1): `docs/claims.md` keeps the live rows; on master, after a batch of merges or when
   `tools/claimslint.py` names `a row docs/claims-archive.md already holds`, the orchestrator runs
   `python3 tools/claimslint.py --archive` (`--servbot` also moves rows whose task is finished in Servbot) and commits both files
   as `[docs] claims: sweep`. `mergetip.sh` sweeps a lane-tip merge itself when archive-held rows are its only claims findings
   (m7-claimsarch1fix: a lane tip that edited `docs/claims.md` before the move), noted in `mergetip.log` and the merge message.
   **Batch merges** (m7-batchmerge1, user ruling RETRO1215-Q1 (a), 2026-12-15): when two or more lane tips are ready, the automerge
   service (`tools/orch_automerge.py`) stacks up to `automerge.batch_cap` (4) of them, oldest first, on one scratch tree
   (`tools/orch/mergetip.sh LANE SHA TEXT LANE SHA TEXT ...`: one merge commit per tip, each with its own `Merge LANE at SHA: TITLE`
   message) and runs ONE merge check (make check + pc-check + pc + mergetests) on the stack. Green: integration fast-forwards to the
   stack, each tip is closed at its own merge commit (`servbot tip merged ID --as SHA`), one `merge.log` line per tip, one event,
   pushed as today. A tip whose scratch merge conflicts with an earlier one leaves the batch and stays ready; a ready tip another
   batch tip's revision holds (an older tip kept open with `servbot tip add --keep`) is left out and closed with that tip. Red
   (or any other failure): nothing merges, the batch's tips are noted in `.team/orch/batchfailed.json` and merge one at a time,
   oldest first, with today's handling (CHECK FAILED holds, conflict trees for the orchestrator), until their revision changes.
   A single ready tip, a tip with a `--rerun`, an untitled one or one of a red batch at the head of the list keeps today's one-tip
   path. Off: `automerge: {batch: false}` in `config/local/orch.local.yaml`; `orch_automerge.py --dry-run --once` prints the batch
   it would build.

   The merge lock covers the scratch build, all pytest parts and the final base check. A second merger exits 3 and
   ready tips wait for the next poll. The build job adds up the stored seconds of the selected files (`count` in
   tools/orch/merge_parts.py, its limits and their measurements beside it). A short selection runs in the build job
   itself and the verdict is a plain PASS. The host then reads that job's `merge.jsonl` and refuses the merge if a selected
   file or a collected test has no result, or if the log names another number of selected files than the worker ran. A long selection, or a short one cut off at `INLINE_CAP` with no failed test,
   returns a file list. The host submits one to four eight-core jobs for all of it and waits for them. See the part IDs in `.team/orch/mergetip.log`. On interruption
   the caller stages the checkpoint as a digest-checked MJS input to run only missing nodes.
   The build and parts source tools/orch/merge_build.sh. A part leaves out `make check` and `make pc-check` (verdicts the
   build job gave on the same commit) and builds the files they ask ninja for, `disc` and `gprobe`. The host checks the build job’s
   merge-products.json digest and includes the required paths in each checkpoint. Before pytest each part
   reports the count and first 20 missing paths. Extra files are harmless. METADATA in merge_parts.py lists
   ignored caches, diagnostics, stamps and timings. Per-test rows stay in the MJS journal. A manual rerun of a held part replaces only
   its confirmed-ended key and reattaches to its siblings. A timeout, missing result or collection error blocks
   integration. A changed integration HEAD restarts the merge against the new base.

## Herdr restarts

Herdr restarts its server occasionally and restores every pane via `claude --resume` / `codex
resume`. Pane names (`mml-orchestrator`, `mml-coder`, `mml-coder2`, `mml-coder3`, `mml-coder4`, `mml-reviewer`, `mml-reviewer2`, `mml-reviewer3`) survive a restart (the retired automater's was lost on 2026-10-17: a pane titled `MML Automater` with no agent name ran `team.sh` from its own `SessionStart` hook and built the columns around itself, hence the title check below); per-pane env
set with `pane split --env` (`MML_ROLE`) does not. Inside Codex this is worse than a simple loss: the
env a worker sees belongs to whichever Codex process started the shared `app-server` daemon, which
may be a pane from a different project entirely. So `MML_ROLE` is only ever a fast-path hint, never
load-bearing: `tools/team.sh`'s `should_run()` checks our own pane's Herdr agent name
(`herdr agent get "$HERDR_PANE_ID"` → `.result.agent.name`) and session title (`herdr pane get` → `.result.pane.terminal_title_stripped`, which answers even before the agent has registered) and refuses to act as orchestrator from a
pane named `mml-coder*`, `mml-reviewer*` (so a future coder5 or reviewer4 is covered) or `mml-automater`, or titled `MML Coder*`, `MML Reviewer*` or `MML Automater`, or if either lookup itself fails — ambiguity must block, not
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

**Strict records (m7-cycle r5).** `tools/team.sh` reads herdr records only through `strict_rec` / `strict_list` (jq definitions `JQ_DEFS`): a pane
record needs nonempty whitespace-free string `pane_id` and `terminal_id` and a string `terminal_title_stripped`; an agent record a string `pane_id`, a
`name` that is a string or null/absent and a string title; a list entry ids and a `name` of that kind; one malformed entry makes the whole list unknown.
Unknown always means refuse / keep the pane / do not close / do not retry: an unusable `agent list` stops the run before anything is closed, an unusable
`pane list` closes no orphan (the records are kept), a split answer that does not parse stops the run (nothing is recorded), and our own agent record
(`get_own_name`: must carry our pane id; `agent_not_found` is the only "not registered yet") that does not parse refuses to run. Every close, in the
name-based pass, the orphan pass and the failure trap, goes through `safe_close PANE TERMINAL AGENTS LABEL`, a wrapper of the one guarded write
function below; a pane that cannot be proven is left alone, and in the name-based pass the run then stops instead of building a second team beside it.

**One guarded write path (m7-cycle r6).** Every herdr call in `tools/team.sh` that changes anything (`pane close`, `pane split`, `pane resize`,
`agent start`, `agent prompt` (including `/rename` and the briefs), `agent rename`) is made by `herdr_write PANE TERMINAL AGENTS LABEL VERB ARGS...` and
nowhere else (`tests/test_team_sh.py` greps the script for it). Targets are always **pane ids**, never agent names. Immediately before the write
it reads, each strictly parsed: `agent get PANE` (what is registered there; a `terminal_id` the record carries must be the expected one), then `pane get PANE`
(the pane exists and its terminal is the expected one), and writes only if all of them agree: the registered state is one of `AGENTS` (`|`-separated:
`@none` no agent, `@unnamed`, an exact name, or `@any` for our own pane only). It refuses (writes nothing, logs why) when a read fails or is
unusable, when the terminal is not the expected one, when the pane is the retired automater (name or title), and, on our own pane, for anything but
our own rename/split/resize on the terminal we started with or when the name or title is a worker's. Returns 95 (replaced terminal), 96 (pane gone), 97
(refused or unknown) or herdr's own exit code. A mismatch or unknown never turns into a write, a retry or a drop of a record. The orphan pass keeps a
record whose pane lookup was unknown (`safe_close` 1) or whose close failed, and drops it only when the pane is confirmed gone or has a different
terminal; the next run closes it once the lookup works again. The final rename of the orchestrator (step 7) happens only when our agent record parses
(unknown: warn and leave it), is not a worker's or the automater's (name or title), and the terminal is still ours; otherwise it warns and does nothing.
Worker-title prefixes are the shared `is_worker_identity` (`mml-coder*`, `mml-reviewer*`, `mml-automater`, titles `MML Coder*`, `MML Reviewer*`,
`MML Automater`; `session_cycle.py` agrees). **Layout:** `pane layout` is parsed by one strict parser before any ownership or resize decision: unique
pane ids, numeric rectangles with positive size, unique nonempty split ids, direction `right`/`down`, ratio strictly between 0 and 1, and every pane of
ours present. A layout that does not parse is a WARN and nothing is resized or moved; a pane whose rectangle is unusable is never taken for ours.
**A resize moves the whole split (m7-cycle r7):** before it, every *member* pane of the split (each pane inside its rectangle, not only the origin the resize
is addressed to) is checked with `herdr_check` (the reads and refusals of `herdr_write` without the write: pane id and terminal as recorded, the agent
state one that we put there, `@none|@unnamed` for a worker pane we split off, `@any` for our own pane); an unknown or replaced member leaves the split, and
the layout, alone (WARN, nothing resized). **Contradicting reads (r7):** an agent answer and a pane answer that name different terminals are *unknown*, not
a replacement: `herdr_write` refuses (97, nothing written) and the orphan pass keeps the record. Replacement is established only by consistent reads: the
pane answer names another terminal and the agent answer does not contradict it (it names that terminal, none, or our expected one while a second pane read
gives the same other terminal again); the record is dropped then, and only then.

**Fallback inventory (reads that can influence a write, and why none can authorize one).** `agent list` / `pane list` discovery (finds candidates only;
every candidate goes through `herdr_write`'s own fresh reads), `reviewer_name_holder_state`, `reviewer_pane_is_vacant` / `reviewer_pane_is_ours` (decide
whether the reviewer start may be *retried*; the retry is again a `herdr_write` addressed by pane id with its own reads), `reviewer_title_is_set`
(decides whether to send `/rename` again or to accept; a failed read means "not set", and the send is guarded), `get_own_name` (our own identity at the
start; the final rename re-reads through `read_agent_state`), `warn_if_automater` (logging), `error_code` (classifies an error already returned by a
guarded write), `read_layout` (a layout is only used after the strict parser, and only feeds `herdr_write` resizes, each guarded, after `herdr_check` of every
member pane of the split: a read of the layout alone never authorizes a resize), `herdr_check` (reads only; its result gates a resize, which is itself a guarded
write). In `session_cycle.py`: the readiness, settle, counter and screen reads decide *when* to try and only ever lead to `Cycle.send`, which re-reads identity
**and applies the whole gate of its phase** (readiness, session, counters) to its own fresh read before writing; the prompt acknowledgement counts as evidence only
if it parses for the pinned pane and terminal. What stays is the inherent gap between the last validating read and the CLI call (herdr has no compare-and-swap).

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

**Retired: parking the automater.** Until 2026-10-17 `team.sh` parked a hand-launched `mml-automater` in a temporary tab while the
columns were split off and put it back (with a recorded way back, terminal-identity checks and an `EXIT`-trap restoration), and
renamed an unnamed pane titled `MML Automater`. All of that is gone with the automater; the automater refusal inside `herdr_write` (read from the pane and the agent record) remains as a
fail-closed guard (by name and by title) in the orphan and cleanup passes so a stale record can never close such a pane.

## Coder brief

Follow `CLAUDE.md` strictly. Tasks arrive from the orchestrator in this pane, naming a report path
under `.team/` with a per-attempt number (e.g. `.team/foo-r1-report.md`; a fix round gets its own new
number, e.g. `.team/foo-r2-report.md` — never reuse the previous attempt's path). For each task: make
the change, run any relevant checks, and leave it **uncommitted** unless the task explicitly says to
commit. Write the exact report file the task named, ending with a line `STATUS: DONE` (files changed,
what you verified, anything uncertain) or `STATUS: BLOCKED` (the question). Never push. Then, as your
last action, reply in this pane with the report path and one line so the orchestrator can see it
without opening the file.

For a sound experiment, put the clean-checkout rerun and its results row in the brief’s acceptance criteria ([Coder rules, Sound experiments](lane-rules.md#sound-experiments)).

Before the report, run `tools/formlint.py --range <base>` (`<base>`: the commit your work started from; it lints the working
tree) and fix what it says: a `PLAIN MATCHES` variant is applied, a `NEEDED` site gets a comment saying what the plain form does
instead (the tool's own `differing lines` and `size A -> B B` figures); put the clean run in the report. `--range` also takes
`HEAD` for a committed range in a worktree at HEAD.

Range checks, for C changes (`.venv/bin/python tools/NAME.py --range <base> <head>` for `formlint` and `extentlint`; `.venv/bin/python tools/xdeclcheck.py --base <base> --head <head>`, exit 0 clean, 1 new findings, 2 error; `extentlint` and `xdeclcheck` read both
commits from git, so any checkout that has them will do; `formlint` lints the tree it runs in; xdeclcheck labels unchanged declaration shapes `inherited`, without failing): `formlint`, `extentlint`, `xdeclcheck`, and `git diff --check <base> <head>`. Put each result in
the report.

To wait for your own long job, start it with `run_in_background` and let its completion wake you. Never
wait with `until ! pgrep -f NAME` (the loop's own command line contains NAME, so it never ends: a coder
sat idle for 2.5 hours this way on 2026-10-11); if you must poll, use `pgrep -x` or a PID (`kill -0 $PID`).

**Final-tree function tests (user 2026-12-01).** The compute farm is retired. `make pc-test` / `make pc-san-test` run in MJS on a
committed revision (`tools/mjs/run.py` or the project submit helper; MJS decides placement, no local fallback): long suites run in
MJS (C20); only the `mjswake.py` waiter uses `servbot job launch --kind local`. Every old farm entry point requires `MML_FARM=1` before
contacting the farm. Servbot's `farmtest` job type keeps its name but defaults to local steps.

## Coder 2 brief

Read after the Coder brief (the same rules apply; this section only changes where things are). You work
**only** in your own git worktree, `~/MML1-decomp`, on branch `decomp`; never touch `master` and never push.
The orchestrator's tasks name **absolute** report paths under `/home/chris/MML1/.team/`
(e.g. `/home/chris/MML1/.team/foo-r1-report.md`): write the report there, not under the worktree's own
`.team/`. Commit on `decomp` when (and only when) a task says so, following CLAUDE.md's commit rules, with
`make check` green at each commit's revision before it merges (docs-only commits exempt: golden rule 3). Reply in this pane as the Coder brief says.

## Coder 3 brief

Read after the Coder brief (the same rules apply; this section only changes where things are). You work
**only** in your own git worktree, `~/MML1-lane3`, on branch `lane3`; never touch `master` and never push.
Your tasks come from the shared queue (any kind its brief names). The orchestrator's tasks
name **absolute** report paths under `/home/chris/MML1/.team/` (e.g. `/home/chris/MML1/.team/foo-r1-report.md`):
write the report there, not under the worktree's own `.team/`. Commit on `lane3` when (and only when) a task
says so, following CLAUDE.md's commit rules, with `make check` green at each commit's revision before it merges (docs-only commits exempt: golden rule 3). Reply in this pane as the
Coder brief says.

## Coder 4 brief

Read after the Coder brief (the same rules apply; this section only changes where things are). You work
**only** in your own git worktree, `~/MML1-lane4`, on branch `lane4`; never touch `master` and never push.
Your lane (revived 2026-10-23) takes the work the task briefs give it (the per-function loop is in `CLAUDE.md`).
Every job, however light (`make check` and `make pc-check` too), runs in MJS on a committed revision (user 2026-12-02; no local fallback).
The orchestrator's tasks
name **absolute** report paths under `/home/chris/MML1/.team/` (e.g. `/home/chris/MML1/.team/foo-r1-report.md`):
write the report there, not under the worktree's own `.team/`. Commit on `lane4` when (and only when) a task
says so, following CLAUDE.md's commit rules, with `make check` green at each commit's revision before it merges (docs-only commits exempt: golden rule 3). Reply in this pane as the
Coder brief says.

## Coder 5 brief

Read after the Coder brief (the same rules apply; this section only changes where things are). You work
**only** in your own git worktree, `~/MML1-swfix`, on branch `swfix`; never touch `master` and never push.
Your tasks come from the shared queue (any kind its brief names; the per-function loop is in `CLAUDE.md`). The orchestrator's tasks
name **absolute** report paths under `/home/chris/MML1/.team/` (e.g. `/home/chris/MML1/.team/foo-r1-report.md`):
write the report there, not under the worktree's own `.team/`. Commit on `swfix` when (and only when) a task
says so, following CLAUDE.md's commit rules, with `make check` green at each commit's revision before it merges (docs-only commits exempt: golden rule 3). Reply in this pane as the
Coder brief says.

## Coder 6 brief

Read after the Coder brief (the same rules apply; this section only changes where things are). You work
**only** in your own git worktree, `~/MML1-lane6`, on branch `lane6`; never touch `master` and never push.
Your tasks come from the shared queue (any kind its brief names; the per-function loop is in `CLAUDE.md`).
Every job, however light (`make check` and `make pc-check` too), runs in MJS on a committed revision (user 2026-12-02; no local fallback).
The orchestrator's tasks name **absolute** report paths under `/home/chris/MML1/.team/`: write the report there, not under the worktree's own
`.team/`. Commit on `lane6` when (and only when) a task says so, following CLAUDE.md's commit rules, with `make check` green at each commit's revision before it merges (docs-only commits exempt: golden rule 3).
Reply in this pane as the Coder brief says.

## Servbot (the work queue)

The queue replaces typing every task into a pane by hand. It is **Servbot**, a standalone tool in its own repo (`~/servbot`, installed as the
`servbot` command by `~/servbot/bin/install.sh`; nothing of MML1 is in it). One SQLite database (`~/.local/share/servbot/servbot.db`; `--db` or
`$SERVBOT_DB`) holds the queues of every project; MML1's is the queue **`mml`**, so its task ids are `mml-<n>` (a bare number works in a pane of this
queue: `export SERVBOT_QUEUE=mml`). The queue's config is `config/servbot.yaml` (panes and tiers, templates in `config/servbot-templates/`, the
`runner` job type, the worker variable `MML_ROLE`); register it once with `servbot queue add mml --config ~/MML1/config/servbot.yaml`. Reference
for every option: `docs/commands.md` and `~/servbot/README.md`.

**Who may do what (user 2026-10-23).** The **orchestrator submits every task**: coder tasks, review tasks and fix rounds. Coders and reviewers
**never create tasks**. A worker only records its own jobs (`servbot job add|launch ... --task ID`), parks its own task on them
(`servbot park ID --job J`) and closes its own task (`servbot done ID --report PATH` / `servbot fail ID --reason ...`). Servbot enforces it
(the project's role rule, not a security boundary): `add`, `next --take`, `start`, `cancel`, `release`, `retry`, `priority`, `job done|fail|cancel`
and the queue registry (`queue add|rm`, `--replace`) refuse when `MML_ROLE` is set (every worker pane has it) and say why, and the worker verbs act
only on the caller's own running task: a positive match of the pane id recorded at `start` (the dispatcher records it; by hand `start --pane-id` or
`next --take --pane-id`) against `$HERDR_PANE_ID`, so a task started without one is the orchestrator's to close. Reads (`ls`, `show`, `claims`, `next`) are open to everyone. Review tasks are added by the orchestrator after reading a coder's
report (the review's brief names the commit range).

**Holding an unstarted task (m7-holdwriter1, 2026-12-14).** Servbot has no hold verb; a task is held by moving it to a model no enabled pane
serves (`servbot model ID claude-fable-5-2 --effort medium`) and released by moving it back (`servbot model ID claude-opus-5-5 --effort medium`).
Neither Servbot nor any watcher undoes this (only `servbot model` writes a `task-model` event). The hold of dualpath1fix1 (12-14 03:09:52) was
undone by the same shell line: its backlog note was `echo "... restore \`servbot model ID claude-opus-5-5 ...\`." >> backlog.md`, and backticks
inside double quotes are command substitution, so writing the note ran the restore (its output, `ID: model claude-opus-5-5 medium`, is what
the note holds). Recipe: run the hold as its own command; write any note that names a command with single quotes or a quoted heredoc
(`cat >> .team/orch/backlog.md <<'EOF'`), never backticks or `$(...)` in double quotes; then check `servbot show ID | grep '^model'` and
the `events.log` tail (exactly one `task-model` line to the hold model) before ending the turn.

**How a task flows.**
1. The orchestrator adds it: `servbot add ID --queue mml --tier haiku|sonnet|opus|codex --brief PATH [--priority N] [--lane L] [--claim X ...] [--after ID ...]`,
   or from a template: `servbot add ID --queue mml --template sweep-batch --set k=v ...` (templates in `config/servbot-templates/`: sweep batch, family
   batch, farm-hit conversion, review, fix round; the brief is written under `.team/briefs/`). **A coder task must carry `--lane L`** (refused at `add`
   otherwise): the lane's pane in `config/servbot.yaml` gives the brief its `{{worktree}}` and `{{branch}}`; `mml-coder`'s worktree is per task (`worktree: task`),
   so its tasks also say `--worktree ~/MML1-farmhits --set branch=farmhits` (the dispatcher checks the pane's cwd against that binding).
   For list-scoped retries, put `## Retry pool` before `Checks:` with one `- unit:function` line per eligible function and one `Allowed exclusions:` line (reason codes or `none`), as specified in [Coder rules](lane-rules.md#coder-rules).
2. `servbot dispatch` picks, for each free pane of the matching tier (the `panes` of `config/servbot.yaml`), the next task (ready follow-ups first,
   then priority, then age; claim overlaps and unfinished deps block). A pane is free when herdr shows it idle and it holds no running task; a parked task permits reuse only under the
   MJS-only rule in "Parking on the final tests" below. A parked local job in the worktree holds the pane.
   If dispatch fails after sending, the failed task keeps its pane until Herdr reports it ready and the visible screen
   clears the task id. A Codex title naming the task or a visible Working status also holds the pane. Check the pane
   before retrying the failed task, since retry clears that reservation. The pane gets a fresh
   session (`/clear` for Claude; `/new` plus Enter on the worktree chooser for Codex, then the cwd and model line are
   checked), one prompt that names the brief, the report path and the exact `servbot` commands the worker may run, and the dispatcher reads the pane
   back to see the prompt landed. Codex can also show the task id in a new title or start a Working line.
   If the normal landing poll finds no proof, Codex gets one final read after `--landing-retry` seconds (default 3).
   Before that, a Claude pane running an older Claude Code than `claude --version` is quit and started again
   (Servbot claudefresh1, m7-claudefresh1; user 2026-11-27 ~19:05) with `config/servbot.yaml`'s `claude.start`: the command
   `tools/team_profile.py --start-args NAME`, the active profile's line that team.sh uses; a failed relaunch skips the pane and leaves the task
   queued (event `relaunch-failed`). This replaces the stopgap `.team/orch/claude-refresh.sh` once that Servbot is installed.
3. The worker submits heavy or long runs to MJS at a named committed revision with the project submit helper, records each job
   with `servbot job add --kind command --task ID --type TYPE --arg KEY=VALUE` only where the queue has an MJS job type
   configured (use that type's argument names), and parks with `servbot park ID --job J`. Otherwise, and for Codex,
   `servbot job launch --kind local --task ID -- python3 /home/chris/mega_job_scheduler/contrib/skills/mjs/scripts/mjswake.py MJS_ID`
   records and runs only the waiter; park on its returned job ID. Follow the MJS skill and the dispatch prompt for submission.
   A Claude pane parks this way on every MJS job it waits on, light ones too, never a wait in the pane (`docs/lane-rules.md` [C28]).
4. The watcher records the job result; the parked task becomes ready with a raised priority, and the dispatcher resumes it on the
   lane that ran it (the same task, no new one). Reuse of its pane follows the MJS-only rule below;
   a ready resume waits until the pane's current task has parked or finished and the pane is idle. A lost connection or a waiter
   timeout is not a job result: keep the MJS ID and retrieve its result, never submit a duplicate because a wait timed out.
5. At the end the worker writes its report (last line `STATUS: DONE` / `STATUS: BLOCKED`) and runs
   `servbot done ID --report PATH`, which refuses a report without the marker. Codex panes cannot call the queue: the dispatcher reaps their task when
   the review file ends as every MML1 review does (the verdict, then `REVIEW: DONE` as the last line; `done_markers` in `config/servbot.yaml`, which keeps the
   review format unchanged; a review with its verdict but not yet `REVIEW: DONE` is still being written) and the pane is idle. The orchestrator then reads the report, merges (only the orchestrator merges and
   pushes) and adds the next task.

**Follow-ups and fix rounds (user 2026-11-17, speedup items 3-4; Servbot a3e5df6).** A follow-up on the same lane is queued at once (queue
everything) but `--after` the previous task's **review**, never just the task: it cannot start before the verdict is in. While that review asks
for changes, Servbot holds the follow-up even though the review task is done (`servbot show FOLLOWUP` lists the blocker: "dependency R asked for
changes (a fix task first, ...)"). The orchestrator then queues the **fix round as its own small task** with **its own review**.
Put the CHANGES review's file name and findings in the fix brief. Using `--after R` would block the fix too.
Re-point the original follow-up at the fix review with `servbot after FOLLOWUP --drop R --add FIX-REVIEW`.
A fix round is never folded into the next large task, and `tools/orch_wake.py` no longer writes findings into a follow-up's brief or
`held-tips.txt`: every CHANGES REQUESTED review wakes the orchestrator with its findings and the follow-up Servbot holds.

**Running it (orchestrator).**
- `servbot dispatch` is a **dry run** unless `--live` is given: it prints what it would send and changes nothing. Start with
  `servbot dispatch --loop`, read what it plans, then `--live --loop` (in a pane of its own or `setsid nohup`). `touch ~/.local/share/servbot/STOP`
  stops it at the next pass; it also holds a lock, so a second one refuses to start. It never touches the orchestrator pane or a pane that is not in
  a queue config.
- `servbot watch` (a loop every 60 s; `--once` for one pass) runs beside it. `servbot ls`, `servbot show ID`, `servbot claims` show the state;
  `~/.local/share/servbot/events.log` is the event trail.
- `servbot web --print-url` prints the phone URL (tailnet address, token in `~/.config/servbot/web-token`); `servbot web` serves it read-only, with a
  switcher for the queues. Details in `docs/commands.md`.
- A dead holder (a pane that crashed with its task `running`): `servbot release ID --orchestrator` (back to the queue) or `servbot fail ID`.
- Another project adds its own queue with `servbot queue add NAME --config FILE`; panes belong to one queue each.

**Parking on the final tests (MJS-only pane reuse, user 2026-12-01).**
Heavy or long jobs run in MJS on a named committed revision in MJS's own clone. Follow the MJS skill, the project submit helper
and the dispatch prompt; a local `mjswake.py` waiter does not build or test in the worktree and counts as an MJS wait here.
When every task commit is in and the quick checks have results:
1. Write the report with everything except the pending job results and `STATUS:`. Record the task's own commits, its review range,
   `Tested: <full committed revision submitted to MJS>`, and each MJS ID and command. Retain checksummary records for the revision
   each check actually ran against; a queued or waiting job is not a PASS.
2. Submit once, record the MJS job and park using the dispatch prompt's recipe. Reply with the report path and stop. If the task is
   parked **only on MJS jobs**, each testing a named committed revision in MJS's own clone, the pane is free and the dispatcher may
   give it the next **unbound** task in the same worktree. Any parked local job that uses the worktree keeps the pane held until
   that job finishes; mixed MJS/local parking also holds it. This covers existing local jobs, not permission to start new heavy local runs.
   Uncommitted edits hold the worktree too (Servbot `tree_dirt`, m7-dirtystart1): while `git status --porcelain --untracked-files=no` lists
   changes there, no other code task (unbound or lane-bound) starts in it; the dispatcher gives it to a free pane with a clean worktree or
   leaves it queued with one note naming the pane, worktree, file count and the lane's parked tasks. Only the parked/ready owner resumes there;
   reviews and untracked scratch files are unaffected. So park with your edits committed, or expect the pane to wait for you.
3. The next task's commits land above the parked task's commits. Never reset, amend or rebase them. A later tip must list every
   contained task (`servbot tip add` records that list); tip and queue mutations remain the orchestrator's work.
4. On resume, read the result for the MJS ID and committed revision originally recorded. Report that revision and its actual result;
   never label a test of a later revision as the parked revision's test. PASS: add the retained result and finish the report after
   every required check has a result. FAIL: fix in new commits above the lane's current commits, list those fix commits in this task's
   report, then submit the required checks at the new committed revision and park again. Identify intervening tasks separately.

The orchestrator queues each lane's next task before the current one ends, so a parked lane always has work, and adds review tasks to
the queue once their build verdict is in.

**Review evidence with intervening tasks.** Review only the task's own commits (list them explicitly if another task intervenes);
commits above its tip belong to their own review, not automatically to this task. Check the MJS job's named tested revision against
the report's `Tested:` line and checksummary records, not the worktree's later HEAD. Fix commits and any later tested revision must be
explicit. The orchestrator runs mergetests on the combined tip, not once per contained task. These are evidence rules; dispatcher
eligibility and flow-report alerts need separate tool changes before they implement pane reuse.

**What a coder runs at the end of its task:** the checks its brief lists, then its report, then `servbot done ID --report PATH` (or `park`), then one
line in the pane with the report path. It never adds tasks; if it finds more work it says so in the report and the orchestrator adds the task.

## Flow report, daily retro, and who may change what

Two timers keep the improvement loop running by itself (user 2026-11-17: "so I don't have to keep asking"; task retro1). Files in
`tools/orch/systemd/`, installed by the user with `tools/orch/install_flow_units.sh` (never by an agent):
- **`mml-flowreport.timer`**, every 15 minutes: `tools/flowreport.py --notify-agent mml-orchestrator` (figures and alerts: `tools/orch/README.md`,
  "Flow report"). A new alert prompts the orchestrator once. The figures live in the SQLite database `.team/orch/flow.db` (it replaced the old
  json, alert-log and state files); the report's "7. Trend" section and `tools/flowreport.py --history KEY` show how a figure moved.
  Three alerts keep work flowing (m7-flowalert1, user 2026-11-27) and come back every 30 minutes while they hold, not after `realert_hours`:
  `coder_starved_minutes` (an enabled coder pane Servbot would dispatch to has had no ready task of its model for 10 minutes: queue from
  `.team/orch/backlog.md`, or tell the user the type has run dry), `coder_type_queue_below` (every enabled coder of a model is on a task with
  nothing queued behind them: queue before one goes idle) and `orch_context_tokens` (the orchestrator's last request carried over 120k tokens:
  write `HANDOFF.md`, then `tools/session_cycle.py --pane "$HERDR_PANE_ID"` at the next quiet point).
- **`mml-retro.timer`**, daily 08:00 local: `tools/orch/retro_queue.py` adds one coder task `mml-retro-DATE` from `config/servbot-templates/retro.md`
  (idempotent per date), using the model of the live code panes (m7-retromodel1, user 2026-11-28). The coder reads the fresh flow figures, the day's changes-requested reviews and
  yesterday's retro, and writes `.team/retro-DATE.md` with one bottleneck and at most three proposals, each marked Tier A or B. Every finding carries
  one class (`docs`, `lint`, `rule`, `code`, `process`; one per finding, `lint` first: `docs/lane-rules.md`, "Reviewer rules"); a class whose seven-day count is three or more gets a lint or a rule line.
  The seven-day count is today's tally plus the `CLASSES: docs=N lint=N rule=N code=N process=N` line (directly above `STATUS: DONE`) of each retro report of the six days before; `retro_queue.py` lists those lines in the task.

**Tier A: the orchestrator applies it, then reports it.** A change inside the existing rules: dispatch order, a fix task first, a new or stricter lint,
a service or script repair, a brief wording that restates an existing rule. It goes through the normal task and review. The orchestrator writes one row
to the retro log (a table of `.team/orch/flow.db`) with `.venv/bin/python tools/orch/retro_log.py add --kind applied --date RETRO-DATE --proposal N --tier A
--metric KEY --task TASK-ID --text "what was applied"` (`--metric` is the figure it should move, a key `flowreport.py --history` knows; `declined` and `reverted`
take the same fields). The next retro task gets these rows as figures: the metric's value before the change and now.

**Tier B: the user decides.** Anything that changes a review rule, a ruling of the user, the merge gate, the golden rules, model or usage settings, or
what is pushed. The orchestrator sends the retro's `## For the user` section to the user as one digest a day and applies nothing from it until the user
answers. A proposal with no tier, or one the orchestrator is unsure about, is Tier B.

**The orchestrator's own part.** On a new flow alert: act on it, or say why not with `.venv/bin/python tools/orch/retro_log.py add --kind alert --text "why not"` (`--task` names the task). When the retro task finishes: read the
retro once, do its Tier A items, send the digest. **Idle lane with an unhandled review** (retro 2026-11-20 #3): when a lane-idle alert and an unhandled CHANGES REQUESTED review (no linked
fix task past the 20-min threshold) name the same lane, triage them together before giving any lane fresh work: the review's fix round (its own task and review) goes first, and a blocker that keeps it from being queued is logged with `retro_log.py add --kind alert`. **Review-streak alert** (retro 2026-11-21 #3): when a lane hits the review-streak alert, its next fix brief maps each still-open finding to its acceptance check and carries the earlier regression cases forward. **Checker-only findings go to the backlog** (user 2026-11-20): when a review of tooling-checker work finds only new checker gaps (no wrong promotion, no game-code or rule violation), merge the work as is, log the gaps in `.team/orch/carried-findings.md` and fold them into one later hardening task; a wrong promotion or a rule/brief violation still gets a fix round. It never edits the retro (the next retro reads the log to judge whether a figure moved).

**Wake close** (retro 2026-11-28 #1 and retro 2026-11-29 #1). Before ending any wake, triage CHANGES REQUESTED reviews with no linked fix task and queue overdue fix rounds first (see **Idle lane with an unhandled review**). For each enabled coder model, count its unbound ready coding tasks (`servbot ls`) and its free coder panes (Servbot's pane config). If the model has more free panes than ready tasks, queue eligible unbound items from `.team/orch/backlog.md` until the ready count reaches the free-pane count or eligible work runs out. Record each remaining shortfall with `tools/orch/retro_log.py add --kind alert`, giving the model, the number of unfilled panes, and the blocking dependency, or the decision owner with its user question ID when the user owns it. Tell the user when a model has run dry. Keep each model's free-pane and ready-task counts from this wake; at the next wake verify that its shortfall was dispatched, or carry it with its existing blocking dependency or decision owner (including the user question ID for a user decision). A repeating starvation alert must point at that logged disposition (retro 2026-11-30 #1).

## Reviewer brief

Read `CLAUDE.md` and `docs/legal.md` first. Review the diff the orchestrator points you to. Report
only actionable findings, most severe first, each with a `file:line`, the problem, and a concrete
fix. Write them to the exact review path the orchestrator named under `.team/` (per-attempt number
included, e.g. `.team/foo-r1-review.md`) — your only write, anywhere — ending with a line
`VERDICT: APPROVE` or `VERDICT: CHANGES REQUESTED`. Do not edit any other file, commit, or run
destructive commands. For the plain-form rules (narrow locals, masks, casts, rereads) you may cite
`tools/formlint.py --range <base> <head>` (in a scratch worktree at `<head>`; `--root DIR` from any checkout) instead of hand
probes: its `PLAIN MATCHES` and `NEEDED ... comment: NO` lines are the finding, with the measured figures. Likewise
`tools/extentlint.py --range <base> <head>` and `tools/xdeclcheck.py --base <base> --head <head>` (from any checkout holding both commits; run with
`.venv/bin/python`) and `git diff --check <base> <head>`: a new `LINT` or `XDECL` line is a finding; xdeclcheck's `inherited` lines do not fail ([C31]/[P20]). As your last action, reply in this pane with the review path and one line.

**Verdict (user 2026-11-24, amended user 2026-11-26).** Except for docs-only findings, `VERDICT: CHANGES REQUESTED` only for a P1 finding or a P2 of class `code`, `rule`, `docs` or `process`. Findings that are all P3, or P2 of class `lint`, get `VERDICT: APPROVE`; the orchestrator carries them into the lane's next brief as "Also first" (no fix round). For docs-only findings, follow `docs/lane-rules.md`, "Reviewer rules" (user 2026-11-26): APPROVE, no fix round, carry into the first commit of the lane's next task and track in `.team/orch/carried-findings.md`; verdict-changing figures or statements (a tier, a test result, a claim), and `code` or `rule` findings, are excluded.

**Lean reviews (user 2026-10-24, saving Codex usage).** A review is a reading of the diff plus the lints; the build and the test suites
are someone else's job:
- **No PC test suites.** Never run `make pc-test`, `make pc-test-quick`, `make pc-san-test`, their `-farm` forms or a mutation run. The
  orchestrator runs the full suites on every merge before it pushes. Where one finding needs evidence, run that one test
  (`build/pc/pc_functest --only NAME`, or one hand mutant of it) and nothing more.
- **No builds of your own.** The orchestrator builds the review tree with `tools/ci_local.sh --steps pc-check --keep` before
  dispatching and puts the verdict line (`make check`, hygiene, `pc-check`) in the brief: cite it, do not rerun it. Run `make check` /
  `make pc-check` yourself only when the brief gives no verdict line (`nice`, at most 4 jobs, output through `| tail`).
- **Allowed in the review tree** (it is a scratch tree, not the coder's): `make expected` (formlint needs it), and `make pc` when one
  functest probe needs the binary. The review file stays your only write outside that tree. No hand mutants of the source: say what a
  mutant would show and the orchestrator or the coder runs it.
- Keep command output short (`| tail`, `| grep`), and do not page through build logs.

The orchestrator, for its part: no Codex review for a fix that touches only comments or docs (it checks those with the lints itself
and says so at the merge); other small fixes are batched into the lane's next review rather than reviewed one at a time. Every change to
code still gets a Codex review.

## Remote check runner (`tools/ci_remote.sh`)

**Not used directly since 2026-10-24 (user):** chris-compiler is now the farm node `chris-box` (22 threads, 58 GB; farm guide section 14), and
the farm is retired 12-01: final tests are local `make pc-test` and `make pc-san-test` (nice, at most -j16),
parked as `servbot job launch --kind local`; builds and `make check` stay in the lane's own tree. The text below describes the script, kept for when the user asks for it again.

The user's 24-thread box on the LAN (`chris-compiler`, `config/runners.yaml`) runs the reproducibility check so that a review or a
merge does not use the local CPU. **Reviewers and the orchestrator may use it in place of `tools/ci_local.sh`**:

    tools/ci_remote.sh --rev SHA                       # clean-tree build, make check (byte-identical), hygiene: ~2 min there
    tools/ci_remote.sh --rev SHA --steps pc-check,pc-test   # plus those PC checks (`--steps all`: every one `ci_local.sh --pc` runs)

It prints what `ci_local.sh` prints (one line per step and `ci_local: <sha>: PASS (...)` / `FAIL (...)`), keeps the logs in
`build/ci_remote/<shortsha>/` and exits with the verdict: 0 pass, 1 a check failed, 2 usage or a busy host, **3 no verdict** (the
connection was lost, the push failed: an error, not a pass). Rules: it tests the commit, not the working tree; one run per host at a
time (a second one gets exit 2, or `--wait SECS` to queue); a failed run's worktree stays on the host for two days (the path is in
the output); `--tool-rev` picks the `ci_local.sh` that runs the check (default your `HEAD`). The PC steps there use the host's gcc: since the 2026-10-23 upgrade of chris-compiler to Ubuntu 24.04 that is this machine's 13.3 (no wrapper, no PPA), so a PC FAIL there is a real one; read the log, don't assume the host. A new host: add it to
`config/runners.yaml`, then `tools/runner_setup.sh NAME` (idempotent; `--check` only reports). Full reference: `docs/commands.md`.
