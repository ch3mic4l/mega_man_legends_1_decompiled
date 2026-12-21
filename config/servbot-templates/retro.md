# Retro {{id}}: the daily flow retro for {{date}}

Report path: `{{report}}` (your only write; last line `STATUS: DONE`).

You are the reader the queue gave this retro to, fresh session. **Read-only:** no builds, no suites, no `servbot`, no herdr, no edits. The one file you write is `{{report}}`.

Read, in this order:
1. `{{flow_report}}` (the figures; its "7. Trend" section shows how six headline figures moved over the last 7 days). A figure's past is read there, or with
   `.venv/bin/python tools/flowreport.py --history KEY` (read-only; KEY is a metric key such as `reviews.last10.rate`; an unknown key lists the nearest ones).
2. Each review below: its numbered findings only (the lines `1. **[P2] class=... `), not the whole file.
{{reviews}}
3. The previous retro: `{{prev_retro|none}}` (`none`: there is no earlier one, skip "Earlier proposals").

**Check before citing.** Every figure and every claim about a review is read from its source in this session. A summary by the orchestrator or a coder is
not a source. (On 2026-11-17 the orchestrator's own summary called six substantive findings "figure and lint mismatches" and left out an idle lane.)

**Classify** each finding that has no `class=` tag. One class per finding. `lint`: the finding is a line that one of the required lints printed, reported as it stands; it takes precedence over every other class. Otherwise the first of these that fits: `rule` (work committed against a brief rule or a ruling of the user), `code` (a defect in the change, tools and tests included), `docs` (a doc, comment or report says something wrong), `process` (queueing, dispatch, waiting, handoff). Give the day's tally.

**Seven days.** The seven-day count of a class is today's tally plus the rows below, each the `CLASSES:` line of an earlier retro report (the six days before {{date}}):
{{classes_7d}}
These rows are the one earlier summary you may use: each was tallied from the original findings by this same procedure. Everything else is still read from its source. A `no retro` or `no CLASSES line` row counts for nothing; if fewer than seven days have a row (today's included), say on how many days the count rests.

**Figures the CHANGES list misses** (computed by the queueing script from Servbot and the report files, one row per window, the retro's own
first): fix rounds and those whose range changes only documents (`no-code`), APPROVE reviews and the findings inside them, evidence-only
findings in all reviews (SESSLOG-Q2: they never make CHANGES, so a rise shows only here), reviews of the retro's own tool tasks and how many
asked for changes, and `unparsed` (a report or range the script could not read; counted nowhere else):
{{figures_7d}}
Quote today's row and say which figures rose against the six days before.

**Then:** name the one bottleneck that costs the most, with its figures. Then at most three proposals, most valuable first. Each has: the change in one or two
sentences; **Tier A or B** (`docs/team.md`, "Flow report, daily retro, and who may change what": A = inside the existing rules, B = anything that changes a review rule,
a ruling of the user, the merge gate, the golden rules, model or usage settings or what is pushed; no tier or unsure is B); the metric key (as `--history` lists it) it
should move and which way; the evidence (`file:line`). A finding class whose seven-day count is three or more gets a proposal for a lint or a rule line, not a reminder. Prefer prevention at
the moment of the act (a hook or wrapper that does the step itself) to another lint at review time, and count the review cost of the retro's
own tool tasks (the table above) against the figure a proposal targets.
**Applied proposals.** What the orchestrator applied from retros of the last 14 days (retro date and proposal number, what was done, the metric key, and the metric's value in the last run before it was applied and in the newest run; `n/a`: that run has no such key):
{{applied}}
For each line: did its figure move the way the proposal said? Judge keep, revert or too early from these figures and the Trend section, and say which in `## Earlier proposals`.
A line marked `REWORK OR DROP` is three or more days old and its figure has not moved (no metric, a value missing, or the same value): judge it
rework or drop, never keep or too early.

**Report form** (under 90 lines): `## Figures`, `## Bottleneck`, `## Proposals` (numbered, the fields above), `## Earlier proposals`, `## For the user` (the Tier B proposals as
yes/no questions, each with the recommended answer first), then, directly above the last line, the tally as `CLASSES: docs=N lint=N rule=N code=N process=N` (today's findings by class: the tagged ones plus your classification of the untagged ones, the five names in this order, a number for each) and the last line `STATUS: DONE`.
