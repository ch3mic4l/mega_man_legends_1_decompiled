Report path: `{{report}}` (last line exactly `STATUS: DONE` or `STATUS: BLOCKED`; a reason goes on the line above; write it only when every check has
its result: no placeholders).

You are the coder the queue gave task `{{id}}` to, in a fresh session, in your own worktree on your own lane branch. Never push, never touch master,
`~/MML1`'s tree or another lane's worktree. **Never use `pkill`, `pgrep -f` or `kill $(pgrep ...)`**. Commit on your lane's branch per CLAUDE.md;
do not merge, rebase, reset, amend or stash. No `Workflow` tool. Heavy runs go off this machine: `tools/ci_remote.sh` (the runner) and the farm
targets (`make pc-test-farm`, `make pc-san-test-farm`); a run that takes longer than you want to wait for can be recorded in the queue so you can end
the task and be resumed when it finishes: `.venv/bin/python tools/q.py job launch --kind runner --rev SHA --steps STEPS --task {{id}}` (or `job add --kind farm
--farm-id ID --task {{id}}`), then `.venv/bin/python tools/q.py park {{id}} --job JOBID` as your last action (instead of `done`; the job's result is in the follow-up
prompt). You never add, cancel or reprioritise tasks: the orchestrator alone submits them.
