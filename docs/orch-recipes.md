# Orchestrator recipes and lessons

Read on demand, not at every start-up (m7-slorch1, sesslog 2026-12-07 item 4: these were copied into every `HANDOFF.md`,
which grew to 53-85 KB). The handoff keeps only state, next actions and open questions
([template](orch-handoff-template.md)). Exact command forms: [command card](command-card.md); options: [commands](commands.md).
The integration branch is `mml1-2.0` (since 1.0.1, 2026-12-21): read "master" and `mml1-1.0` in older notes as `mml1-2.0`; local `master`
is the docs-only orphan, never merged either way. Push = `git push origin mml1-2.0` after each green gate, never forced (user 2026-12-20,
FOUND-Q2). `mml1-1.0` is frozen: only outside pull requests go in, then `mml1-1.0` is merged into `mml1-2.0` on demand, never back (FOUND-Q3).

## After a cycle (start-up)
1. `herdr agent get mml-orchestrator` must resolve, else `herdr agent rename wC:p1 mml-orchestrator` (wakes need the name).
2. `.venv/bin/python tools/orch/status.py` for the digest (tips, tasks per coder type, idle coders, unread wakes, MJS jobs, gate);
   no hand sweep of `servbot ls`, `herdr agent get` loops or pane reads.
3. Read wakes in full: `tools/orch/wakeread.py` and `--name automerge` (never `| head`).
4. Never ask in a blocking dialog: questions go to `.team/orch/questions-next.md`, a Herdr notification, and the end of the reply.

## Habits that cost a request each time
- Never `sleep N; cmd` (the harness blocks it): wait with `mjswake.py --detach --wake mml-orchestrator ID` or a background job.
- Python tools run as `.venv/bin/python tools/...` (most are not executable; `tools/mjs/run.py` is not).
- `mjs status ID` (there is no `mjs show`); the automerge driver is `tools/orch_automerge.py` (not under `tools/orch/`).
- No `servbot panes`, `servbot blocked` or a bare `servbot --orchestrator` (`--orchestrator` belongs to verbs such as `retry`): see `servbot --help` once, or the command card.

## Briefs and fix rounds
- Paired briefs: `.venv/bin/python tools/orch/mkbrief.py SPEC.py` (writes files only; then `servbot add` the code row and the review
  row). A review row also needs `servbot after REVIEW --add CODE`: `servbot add --of` does not gate it.
- Fix rounds: `[MODEL=...] [NOFARM=1] bash tools/orch/fixround.sh NAME LANE WT PANE BRANCH REVIEWFILE PRIO WORKFILE`
  (`fixround-sol.sh`: Sol fix, Opus review). Its first Work line says "Fix the findings of the review X": for a failure that is
  not a review, reword it before dispatch.
- Before a tool brief from a backlog carry, grep the open tips' titles and tasks for a duplicate.

## Queue lessons (numbered as in the handoffs; gaps are retired lessons)
1. A tip that carries a fix round: `--task` names only the fix task, plus `--fixes ORIGINAL`.
2. A note to a pane: `herdr agent prompt NAME "$MSG"`, then read the pane to see it landed.
4. Dependencies on merged work: `servbot after ID --add-merged TASK`.
5. A failed automerge retries only after `.team/orch/checkfailed.json` loses the tip's key (or its rev changes); it polls every 120 s.
6. `lane4-switch.sh opus` also needs `mml-coder4: lean.opus_medium` in `config/local/team-profiles.local.yaml`.
9. An unbound task may land on a lane whose Step 0 merge then conflicts: check where it landed.
10. A tip held because a contained task has no approved review: `servbot tip edit tN --fix TASK --note WHY` when an approved fix
    round carries it or it only touched its own claim rows.
11. `servbot tip add` supersedes the lane's open tips, even one being merged: add `--keep` while a tip of that lane is merging.
12. `servbot model` refuses a same-provider code/review pair in either order: to swap Sol and Opus, hop the review via another model first.
16. After a hand merge of a tip whose automerge conflicted: `git worktree remove --force` its `~/.cache/mml-tmp/mergetip.*/tree`,
    `rm .team/orch/merge-conflict` (a stale marker blocks automerge), then `tools/orch_automerge.py --once --dry-run` must name
    the next ready tip.
17. Close a lane-bound task by hand in ONE command line: `servbot retry ID --orchestrator && servbot start ID --pane orchestrator
    --lane LANE && servbot done ID`, then grep `events.log` for a later dispatch (a split sequence let the dispatcher re-send it).
    Brief-side reportlint [O7]: add `Demote: unit:name` to the brief yourself.
18. Never `--after` between two tasks bound to the same single pane: the flow check does not count a dependency-blocked task and
    raises a false `coder_type_queue_below`.
19. See "Briefs and fix rounds": a review row needs `servbot after REVIEW --add CODE`.
20. While a lane-bound task is failed, the dispatcher gives that lane's coder unbound rows: `servbot retry ID --orchestrator` the
    bound task before adding rows; a misplaced unbound row: `servbot fail ID --reason ..`, then `servbot retry ID --orchestrator --unbind`.

Retired: 3 (2.0 study merges beside the 1.0 integration branch: 2.0 tips now go through the queue like any tip), 7 (orchestrator ran a coder's `make check` locally) and 8 (local hand merge): every job goes through MJS (user
2026-12-02 16:5x); the hand merge is the MJS recipe below.

## Hand merge via MJS
1. `git worktree add --detach ~/.cache/mml-tmp/tNNNmerge/wt mml1-2.0`; there `git merge --no-ff --no-edit -m "Merge LANE at FULLSHA: TITLE"`
   (plus trailers). Resolve by line numbers: `docs/commands.md` holds a literal `<<<<<<<` string, so check
   `grep -c '^<<<<<<<\|^>>>>>>>'` is 0 before the commit.
2. One MJS job at the merge SHA, from `~/MML1` (scratch worktrees lack submodules):
   `.venv/bin/python tools/mjs/run.py MERGESHA -d --home-only --priority 50 -c 8 -m 12G -t 2h -n mml-tNNNmerge --key mml-tNNNmerge-MERGESHA --
   bash -ec '[.venv/bin/python tools/demotecheck.py HEAD^2 --against HEAD^1 &&] .venv/bin/python configure.py --version us [--force-splat] &&
   ninja -j$MJS_CPUS && ninja -j$MJS_CPUS expected && make check && make pc-check && make pc &&
   .venv/bin/python tools/orch/mergetests.py --base HEAD^1 --failed /tmp/mt.failed || { cat /tmp/mt.failed; exit 1; }'`.
   demotecheck only when `src/` changes, and `--against HEAD^1` (not `--base HEAD^1`, which flags the integration branch's own
   promotions); `--force-splat` when `config/symbols*` or a splat yaml changed; add the release pytest files when release config changed.
3. Wait: `python3 ~/.claude/skills/mjs/scripts/mjswake.py --detach --wake mml-orchestrator ID`.
4. Green: `flock .team/orch/gate.lock git merge --ff-only MERGESHA` on `~/MML1`'s `mml1-2.0` (only if it is still `HEAD^1` of the
   merge, else redo), a `merge.log` line, `servbot tip merged tN --as SHA`, push, `git worktree remove`.

## Tip tests by hand (automerge off)
`servbot job launch --kind command --type farmtest --arg steps=pc-check,pc-test --arg rev=FULL` and `servbot tip edit tN --job JID`.
No verdict (the submit timed out) = retest the same way. TIP READY repeats about every 5 minutes while a tip waits: ignore repeats
for a tip being merged.

## Servbot odds and ends
- A relative report path in a running row (`servbot ls --state running --json`): close it by hand with `servbot done ID --report ABS`.
- MJS pytest jobs need `configure.py`, `ninja` and `ninja expected` first.
- Flow-alert dispositions: `.venv/bin/python tools/orch/retro_log.py add --kind alert --text ...`.
