## Report
What you did and the check lines (each tool's result, not "clean"), the commits (subject lines), what you left and why, open questions.
Then submit the final tests on the committed HEAD to MJS (no local fallback), launch only the `mjswake.py` waiter with `servbot job launch --kind local` and park (`docs/lane-rules.md`, "Parking on the final tests"); when the task comes back RESUMED with PASS, finish the report and run `servbot done {{id}} --report {{report}}` from your worktree and reply in the pane with the report path and one line.
