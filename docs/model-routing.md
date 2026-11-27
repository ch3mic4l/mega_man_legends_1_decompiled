# Choosing a model for decompilation work by function size

Lessons from this project (2026-10-09 to 2026-11-02), kept for future projects. For a byte-matching
decompilation, the size of the target function (bytes of MIPS code) was the best predictor of which model
could match it within budget:

| Function size | Model that worked | Notes |
| --- | --- | --- |
| < 128 B | Haiku | ~84 % matched in a cheap swarm worker |
| 128-255 B | Haiku first pass, Sonnet for its give-ups | Haiku ~48 % |
| 256-999 B | Sonnet | Haiku fell to ~18 %; Sonnet matched most of what Haiku gave up |
| 1,000 B and up, and every give-up of the two above | Opus (or GPT Sol high) | Also anything needing headers, the permuter or a FUNCTIONAL fallback |

`make check` (byte-identical rebuild) proves every match, so a weaker model only costs throughput and review
rounds, never correctness. That is what made a cheap first pass worth running.

## The evidence

- **Haiku 5.5 swarm, wave 5 (2026-10-11):** 341 workers, 242 matched, 479 give-ups (442 of them out of call
  budget), ~3 h, 24M tokens. Yield by size: < 128 B 84 %, 128-255 B 48 %, 256-399 B 18 %, 400-600 B 18 %.
- **Sonnet 5.5 pilot, wave 8 (2026-10-13):** matched 11 of 13 families (352-424 B) that Haiku had failed.
  After that the user split the work: Haiku swarm for easy functions (mostly < 256 B), Sonnet swarm for
  Haiku's give-ups and the 256-999 B range, families first.
- **Sonnet wave 20 (2026-10-18):** 416 candidates (91 never tried, 325 Haiku give-ups); 202 matched, many
  of the give-ups were "needs header" (a worker may not edit `include/`), not model limits.
- **Fable wave 27 (2026-10-22, one-off):** matched ~87 % of the Haiku/Sonnet give-ups it attempted. So on
  the hard pool the blocker was model strength, not the task.
- **Opus 5.5 lane (coder5, 2026-10-22):** 12 hard-pool functions in ~4 h 20 min (2 review rounds), then 11
  FUNCTIONAL-to-MATCHING in ~2 h 15 min (all review findings were wording or figures). Kept on Opus.
- **Late waves:** wave 28 still hit ~48 % on the give-up pool; wave 29 fell to 40 %. The rule then was to
  stop swarms below ~15-20 % and hand the rest to pane lanes.

### Haiku by finer size band

Waves 1-5 counted per unique function, not per attempt. A function counts as matched if Haiku matched it
in any wave: 591 matched, 1,202 never matched. A retried function had several tries, so these rates are
higher than a first-try rate. That is why the < 128 B row reads 64 % here and 84 % in wave 5 alone.

| Function size | Haiku matched |
| --- | --- |
| < 128 B | 64 % |
| 128-159 B | 43 % |
| 160-191 B | 38 % |
| 192-223 B | 33 % |
| 224-255 B | 24 % |
| 256-399 B | 22 % |
| 400-599 B | 14 % |

- 128-179 B: 42 %. 180-255 B: 29 %.
- The rate drops steadily as size grows; there is no single cliff. The biggest drop is after 192-223 B.
- **Suggested cut:** run Haiku first up to ~180 B and Sonnet first from ~180 B. Above 180 B, Haiku fails
  about 7 times in 10, and each give-up spends the worker's whole call budget before Sonnet starts.

## Cost notes

- A Haiku worker was not cheap at first: the first 220 functions cost about the same as Sonnet per function,
  because every worker started at ~84k tokens of context: a 123 KB CLAUDE.md (mostly a 109 KB commands table),
  re-read every turn. Cutting CLAUDE.md to ~17 KB (later ~7.5 KB) and capping each worker's tool calls
  (peak context under ~100k) is what made Haiku pay off.
- Opus costs much more per token. While the pool still held Sonnet-sized work, Opus lanes got only the
  hardest tasks and were allowed to sit idle.
- **Token use, measured 2026-11-11..16** (usage review of the session logs; changes committed 49958e8f5, df8cd60c7): 71 % of
  Claude usage was cache reads, so cost is roughly requests x context size, not output. The orchestrator spent 86 % of its tokens
  on wake turns (a turn to note a passed farm test or fold a P2 finding re-reads the whole context). One lane6 session opened
  with about 60 single greps, each re-reading 100-145k of context, and the lanes had written about 190 one-off search scripts
  under `build/pc`. The fixed context loaded into every turn was also large: the coder rules sheet 44 KB (38 KB of it
  per-function rules a route task never needs), `MEMORY.md` 23 KB, the skill listing 21 KB.

## What changed by the end

By 2026-11-02 the easy and medium pools were used up: what was left was Opus or GPT Sol level work
(stage FUNCTIONALs, big families, rulings-heavy cleanups). The user then lifted the "Opus lanes hard-only"
rule: any coder lane may take any task.

## Sol and Opus lanes (2026-11-03)

After a week with two GPT 6.1 Sol (high) coder lanes beside four Opus 5.5 (high) lanes and three Sol swarms,
the work is routed like this:

| Work | Coder | Reviewer |
|---|---|---|
| Easy-first ASM to MATCHING, retry sweeps, measure-first compiler settings, family batches | Sol | Opus high |
| Big FUNCTIONALs, PC-port and Jev bugs, struct and type work, naming passes, tooling, fix rounds, borderline promotions | Opus | Codex (Sol) |
| Swarms | Sol, only when the user asks, on leftover Codex usage | Opus high |

Note:
- Speed and cost on the same function: Sol 9 min 41 s and 18.5k tokens; Opus 27 min 50 s and 70.9k tokens.
- Approval at the first review: Sol 63-80 %, Opus 32-35 %.
- Blocked tasks: Sol 7, Opus 0.
- Sol's misses are refused forms: 14 in stagefam1, 4 of 9 in swarm 1, 2 in solsw2 (Stage_choice_increment, Stage_choice_set) and 3 in solsw4.
  So Sol promotions get the refused-forms checklist at the top of the brief (`docs/lane-rules-promotion.md` [P13]), paste the
  devicelint and formlint output in the report, and the orchestrator re-runs both lints before queuing the review.
- Reviewer depth: in a planted-fault test, Opus at medium effort caught 2 of 6 faults and Codex caught 6 of 6. Opus
  reviewers now run at high effort.
- The easy pool is used up: swarm 3 had only 11 untried functions left, so the split stays at 2 Sol and 4 Opus lanes.

**Hard rule (user 2026-11-03): a review always goes to a model from another provider than the coder's.** A model
never reviews work its own provider produced. Sol work goes to Opus, Opus work goes to Codex. No single-reviewer
or same-provider trials.

## Advice for a future project

1. Bucket the function list by size before starting.
2. Run a cheap Haiku pass on the functions under ~180 B first (see the finer bands above), with a slim
   brief and a call budget per worker.
3. Run Sonnet on Haiku's give-ups and the ~180-999 B range, families first.
4. Give the rest (1,000 B+, what both gave up, header or struct work) to Opus or GPT Sol lanes that can
   edit headers, run the permuter and fall back to FUNCTIONAL.
5. Track the hit rate per wave, and stop a tier once it falls below ~15-20 %.
6. Review every wave with a model from another provider; byte matching does not catch PC-safety or
   naming problems.
7. Count requests x context, not output: keep the fixed context small (split rules sheets by task kind so a task loads
   only its own, keep the memory index to one short line per entry, hide unused skills per worktree).
8. Let the waiter, not the model, handle routine events: a passed farm test or a minor review finding folded into the next
   brief costs a full-context turn if the orchestrator wakes for it (`tools/orch_wake.py` since 2026-11-15). Wake the model only
   for decisions, failures and serious findings, and log what was handled so it can still be reported.
9. Batch lookups (several questions per call) and hand any hunt of more than about five searches to a subagent or one script.
10. Give recurring search work one tracked tool (`tools/pc/routesearch.py`) instead of a new scratch script per task: it keeps
    output short and the knowledge shared.
11. Keep orchestration state as objects in the queue, not as text files the model edits: a lane tip (`servbot tip`, 2026-11-15)
    derives waiting, held, failed or ready from its test job and its tasks' latest reviews, so a passed test, a folded finding
    and an APPROVE need no model turn at all; the merge runs itself (`tools/orch_automerge.py`) and the model wakes at the result.
    APPROVE had been the largest wake class (139 reviews in five days).
12. Turn review findings that recur into lints the coder runs last (`tools/routelint.py`, `tools/reportlint.py`, 2026-11-15). A tally
    of 184 findings in 106 changes-requested reviews: about 100 needed judgment (claims wider than their evidence, wrong figures),
    but the mechanical ones (a stale `Tested:` revision, release evidence from another or a dirty tree, a named check with no
    result line, an undisclosed inherited forge, DONE over an undone item) came back again and again, each costing a fix round.
    Let reviewers take the lint lines as findings and spend their reading on what needs judgment.
13. Put the fixed parts of a brief in a template (`servbot add --template route-step --set ...`) and write only what changes.
14. Word a rule by what the queue does with it: a new rule asked for `STATUS: BLOCKED` on any undone item, but BLOCKED fails the
    task and dispatches no review, so every lost fight would have stalled a lane. An item open after the full time box stays
    DONE, named as not done with its best result and lever.
15. Track the scripts the team runs on: the orchestrator's merge and gate scripts and the swarm tooling lived untracked in
    `.team/` (one hand-edited gate copy per gate) until 2026-11-15 (`tools/orch/`, `tools/swarm/`). Land rules that lanes read
    live in the same commit as the tools they name.
11. Keep orchestration state in the queue, not in text files the model edits. Since 2026-11-15 a lane tip is a Servbot object
    (`servbot tip add --lane L --rev SHA --task T --test --title TEXT`): its status (waiting, held, failed, ready) is read off its
    farm test and its tasks' latest reviews, so `held-tips.txt` and `pending-merges.txt` and the hand edits that kept them right are
    gone. With `tools/orch_automerge.py` running, an APPROVE (139 reviews in five days, the largest wake class left) no longer wakes
    the orchestrator: a ready tip merges with `make check` + `make pc-check`, and the model wakes once, at the AUTOMERGE line. The
    twice-daily gate still stands between a merge and a push.
12. Turn findings that reviews keep sending back into lints the coder runs before the report. Of 184 findings in 106
    changes-requested reviews (2026-11-10..15), about 100 needed judgment (claims wider than their evidence, wrong figures); the
    mechanical rest became `tools/reportlint.py` (tested revision is HEAD, cited release-check results record that revision and no
    uncommitted files, every check the brief names has a result line, DONE over an item the summary says was not done) and
    `tools/routelint.py` (each press header names its inherited forges, the last check after the last press, no press past the
    frames). Ten reviews alone asked for a release-check rerun on the committed tip. A lint line costs the coder seconds; the same
    finding costs a review round and a fix task.
13. Check a new rule against how the queue reads it before adopting it. The lint's first wording said an item left undone is
    `STATUS: BLOCKED`, but a BLOCKED report fails the task and dispatches no review, so every lost boss fight would have stalled
    its lane. The rule became: an item open after the full time box stays DONE, named as not done with its best result and lever;
    BLOCKED only when the task cannot go on.
14. Track the scripts the orchestration depends on, and make recurring conflicts a resolver's job. The merge and gate scripts
    lived untracked in `.team/orch/` (a new `gateN.sh` copy per gate); they are `tools/orch/` since 2026-11-15, with state left in
    `.team/orch/`. Two decomp merges in one day stopped on the release test's milestone-count asserts, each a by-hand resolve plus a
    6-minute pytest run; `tools/orch/relmerge.py` now sets those counts from the merged config.
15. A patch from another session that touches a file with the user's uncommitted edits is staged hunk by hand (only its own
    block of `config/servbot.yaml` went in), never with `git add` on the whole file.
