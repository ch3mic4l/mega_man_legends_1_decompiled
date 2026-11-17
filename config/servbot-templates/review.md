# Review {{id}}: {{title|a coder's diff}}

Review path: `{{report}}` (last lines `VERDICT: APPROVE` or `VERDICT: CHANGES REQUESTED`, then `REVIEW: DONE`).

You are the reviewer the queue gave this review to, fresh session. Read `CLAUDE.md`, `docs/legal.md` and the Reviewer rules (`docs/lane-rules.md`), then
the coder's report `{{coder_report}}`{{task_note|}}. Review in **`{{tree}}`** (a clean tree at `{{head}}`, prepared for you; leave it in place), range
**`{{base}}..{{head}}`**.
{{focus|}}
Run `make check`, `make pc-check`{{more_checks|}}, `tools/formlint.py --range {{base}} {{head}}` (after `make expected`), `tools/extentlint.py --range {{base}}
{{head}}`, `tools/xdeclcheck.py --range {{base}} {{head}}`, `git diff --check {{base}} {{head}}`. `nice -n 19`, at most 4 jobs. No herdr. Only actionable
findings, most severe first, each headed `N. **[P1..P3] class=WORD` with `file:line`, the problem and a concrete fix. One class per finding. `lint`: the finding is a line that one of the required lints printed, reported as it stands; it takes precedence over every other class. Otherwise the first of these that fits: `rule` (work committed against a brief rule or a ruling of the user), `code` (a defect in the change, tools and tests included), `docs` (a doc, comment or report says something wrong), `process` (queueing, dispatch, waiting, handoff). Your only write is the review file.
