# Function and task-type rules: index (which sheet a task reads)

The old function sheet (2026-11-15 to 2026-11-27) was split by task type in m7-rulesplit1 r1. `CLAUDE.md` and "Coder rules" in
`docs/lane-rules.md` apply to every task. Read the sheet(s) your task needs from `/home/chris/MML1/docs/`, whole, once, before the
first edit; their rules bind whether or not you read them. A tooling, test or docs task (`tools/`, `tests/`, `config/`, `docs/`,
`src/pc/` only) reads none of them.

| Task type | Sheet | Covers |
|---|---|---|
| decompile, match, promote, FUNCTIONAL, FAKEMATCH, functests, any edit to game C (`src/` outside `src/pc/`, `include/`) | `docs/lane-rules-promotion.md` | the loop, refused forms, MATCHING rulings, FAKEMATCH, pads, the lints before each commit and before the report |
| renames, the naming pass, name rows, claims for renames | `docs/lane-rules-naming.md` | naming files, the naming pass, ruling 23, namepreflight evidence, stale claims |
| routes, cards, press files, release entries, the release check | `docs/lane-rules-route.md` | routelint and the chain table, state identity, routesearch, PC timing and the frozen route model |

Reviewers: a range that promotes or changes game functions is judged by the promotion sheet; a rename by the naming sheet; a route by
the route sheet. The reason, date and full old wording of every rule (tagged `[ID]` in the sheets) is under `### ID` in
`docs/lane-rules-history.md` (not read by tasks).

Applies to all (orchestrator process) [X1]: the sanitizer suite runs at the merge gate only; a lane's local test (farm retired 12-01) is the
orchestrator's lane-tip test (`--arg steps=pc-check,pc-test`); decomp work may go to any lane; if Codex is out of usage, Opus reviewers review.

## Naming a demotion in a brief

A brief that lets its task demote a function ([C31]: wrap a MATCHING or FAKEMATCH function in `#ifdef NON_MATCHING`, return it to
FUNCTIONAL or `INCLUDE_ASM`, or turn MATCHING into FAKEMATCH) names it on a line that starts with `Demote` (list marks, `>` and `*`
before it are fine; `Demotes`/`Demoted` also count; case-sensitive):

    Demote: st05:func_80112345, Pl_move_step (D7 view refused, user 2026-11-26)

A bare name names that function in every unit; `unit:name` (`main`, `logo`, `st05`, `shl_03`, `support`) only there; a renamed
function may be named by its old or new name. The orchestrator's merge (`tools/orch/mergetip.sh`) runs `tools/demotecheck.py`, which
compares every function's tier at the lane tip with its merge base with master (units a changed header reaches included, each revision's own unit config): a lowered function (FUNCTIONAL to ASM too) that no
brief of the tip's tasks and fixes names holds the tip (`CHECK FAILED (demotions no brief names: ...)`). A coder can run it on the
range before the report: `.venv/bin/python tools/demotecheck.py HEAD --brief BRIEF`.
