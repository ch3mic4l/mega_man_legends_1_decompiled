## Report
What you did and the check lines (each tool's result, not "clean"), the commits (subject lines), what you left and why, open questions.
Then launch the local final-test job on HEAD (`servbot job launch --kind local`, nice, at most -j16; farm retired 12-01) and park (`docs/lane-rules.md`, "Parking on the final tests"); when the task comes back RESUMED with PASS, finish the report and run `servbot done {{id}} --report {{report}}` from your worktree and reply in the pane with the report path and one line.
