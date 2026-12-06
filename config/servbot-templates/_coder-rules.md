Report path: `{{report}}` (last line exactly `STATUS: DONE` or `STATUS: BLOCKED`; a reason goes on the line above; write it only when every check has
its result: no placeholders).

You are the coder the queue gave task `{{id}}` to, in a fresh session. Your worktree is **`{{worktree}}`** and your branch **`{{branch}}`** (lane {{lane}}): work only
there. Never push, never touch master, `~/MML1`'s tree or any other worktree. **Never use `pkill`, `pgrep -f` or `kill $(pgrep ...)`**. Commit on your lane's branch per CLAUDE.md;
do not merge, rebase, reset, amend or stash. No `Workflow` tool. Heavy or long runs (`make pc-test`, `make pc-san-test`, permuter runs; C20) go through MJS on a committed revision
(`tools/mjs/run.py REV ... -- CMD`, MJS decides placement, no local fallback); wait on one with
`servbot job launch --kind local --task {{id}} -- python3 /home/chris/mega_job_scheduler/contrib/skills/mjs/scripts/mjswake.py MJS_ID`
(only the waiter runs locally), so you can end the task and be resumed when it finishes. Then `servbot park {{id}} --job JOBID` as your last action (instead of `done`; the job's result is in the follow-up
prompt). You never add, cancel or reprioritise tasks: the orchestrator alone submits them.
