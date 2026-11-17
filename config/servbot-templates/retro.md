# Retro {{id}}: the daily flow retro for {{date}}

Report path: `{{report}}` (your only write; last line `STATUS: DONE`).

You are the reader the queue gave this retro to, fresh session. **Read-only:** no builds, no suites, no `servbot`, no herdr, no edits. The one file you write is `{{report}}`.

Read, in this order:
1. `{{flow_report}}` (the figures, as numbers in `{{flow_json}}`).
2. Each review below: its numbered findings only (the lines `1. **[P2] class=... `), not the whole file.
{{reviews}}
3. The previous retro: `{{prev_retro|none}}` (`none`: there is no earlier one, skip "Earlier proposals").

**Check before citing.** Every figure and every claim about a review is read from its source in this session. A summary by the orchestrator or a coder is
not a source. (On 2026-11-17 the orchestrator's own summary called six substantive findings "figure and lint mismatches" and left out an idle lane.)

**Classify** each finding that has no `class=` tag as one of: `docs` (a doc or comment is wrong), `lint` (a lint or tool would have caught it), `rule` (work
committed against a brief rule or a ruling of the user), `code` (a defect in the change), `process` (queueing, dispatch, waiting, handoff). Give the tally.

**Then:** name the one bottleneck that costs the most, with its figures. Then at most three proposals, most valuable first. Each has: the change in one or two
sentences; **Tier A or B** (`docs/team.md`, "Flow report, daily retro, and who may change what": A = inside the existing rules, B = anything that changes a review rule,
a ruling of the user, the merge gate, the golden rules, model or usage settings or what is pushed; no tier or unsure is B); the figure in `{{flow_json}}` it
should move and which way; the evidence (`file:line`). A finding class seen three times in seven days gets a proposal for a lint or a rule line, not a reminder.
For each proposal of the previous retro that `.team/orch/retro-log.md` marks applied: did its figure move? Say keep, revert or too early.

**Report form** (under 80 lines): `## Bottleneck`, `## Proposals` (numbered, the fields above), `## Earlier proposals`, `## For the user` (the Tier B proposals as
yes/no questions, each with the recommended answer first), then the last line `STATUS: DONE`.
