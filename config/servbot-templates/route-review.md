# Review {{id}}: {{title|a route task}}

Review path: `{{report}}` (last lines `VERDICT: APPROVE` or `VERDICT: CHANGES REQUESTED`, then `REVIEW: DONE`).

Reviewer rules: `/home/chris/MML1/docs/lane-rules.md`, "Reviewer rules"; lean (no builds, no PC suites). Review the range `BASE..tip` that `{{coder_report}}` names, in `{{tree}}`, against the brief `{{coder_brief}}`.
First run the two lints there and take their output as findings (do not look for the same things by reading): `.venv/bin/python tools/routelint.py --range BASE TIP` (inherited forges named in each press header, each route's end checked, no press past its entry's frames) and `.venv/bin/python tools/reportlint.py {{coder_report}} --brief {{coder_brief}}` (the tested revision, the release evidence's recorded revision, the checks the brief names, DONE against undone items).
Then what needs judgment: each leg earned by inputs (no forge, no RAM poke; a gdb diagnostic is never a claimed result) against retained captures; every Redux comparison reaching past the title to the card's Continue; every pickup against retained captures; no other lane's entry edited; what stays forged disclosed in milestones and docs; any game-C fix for PS1 byte identity and a test; claims no wider than their evidence; no game data committed.{{focus|}}
Give each finding a priority and a class at the start of its list item (`1. **[P2] class=WORD`; `docs`, `lint`, `rule`, `code` or `process`), a `file:line`, the problem and a concrete fix.
Write `{{report}}` ending with `VERDICT: APPROVE|CHANGES REQUESTED` then `REVIEW: DONE`.
