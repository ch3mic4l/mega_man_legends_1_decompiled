# Review {{id}}: {{title|a coder's diff}}

Review path: `{{report}}` (last lines `VERDICT: APPROVE` or `VERDICT: CHANGES REQUESTED`, then `REVIEW: DONE`).

You are the reviewer the queue gave this review to, fresh session. Read `CLAUDE.md`, `docs/legal.md` and the Reviewer rules (`docs/lane-rules.md`), then
the coder's report `{{coder_report}}`{{task_note|}}. Review in **`{{tree}}`** (a clean tree at `{{head}}`, prepared for you; leave it in place), range
**`{{base}}..{{head}}`**.
{{focus|}}
Run `make check`, `make pc-check`{{more_checks|}}, `tools/formlint.py --range {{base}} {{head}}` (after `make expected`), `tools/extentlint.py --range {{base}}
{{head}}`, `tools/xdeclcheck.py --range {{base}} {{head}}`, `git diff --check {{base}} {{head}}`. `nice -n 19`, at most 4 jobs. No herdr. Only actionable
findings, most severe first, each headed `N. **[P1..P3] class=WORD` (`docs`, `lint`, `rule`, `code` or `process`: Reviewer rules) with `file:line`, the problem and a concrete fix. Your only write is the review file.
