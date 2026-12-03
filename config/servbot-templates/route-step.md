# Task {{id}}: {{title}} (lane {{lane}}, 1.0 path, M10)

Report path: `{{report}}` (last line exactly `STATUS: DONE` or `STATUS: BLOCKED`; a reason goes on the line above). Write `STATUS:` only when everything is committed and the report names the real tip.

You are the coder the queue gave task `{{id}}` to, in a fresh session, in **`{{worktree}}`** on branch **`{{branch}}`**. Never push, never touch master or `~/MML1`'s tree (you may *run* `~/MML1/bin/pcsx-redux/pcsx-redux`). Never reset, amend or rebase. Redux is black-box only (`docs/legal.md`). Read `/home/chris/MML1/docs/lane-rules.md`, "Coder rules".
**Start:** {{start|the review of your previous task, when item 0 or 0b names one: fix its findings first, in their own commit(s)}}. {{merged|Do not merge master unless needed (say why).}} BASE = HEAD (or the review-fix commit).
**Usage note (user 2026-11-11):** lean. Short tool output, lookups in batches (lane rules, "Keep your context small").
**Time box:** {{timebox|4 h}}. Do NOT write STATUS before its last 15 minutes unless every item is done; when one approach fails, try the next (another weapon, another path, a hill climb, a split card) and keep going. An item still undone at the end is `STATUS: BLOCKED` with the reason on the line above, never DONE.

Context: {{context}}

Do:
0. Review findings, own commits.{{review_note|}}
{{do}}
A PC stop or wrong behaviour found on the way: fix it (game C keeps PS1 bytes: `make check`; or `src/pc`), with a test.
Search with `.venv/bin/python tools/pc/routesearch.py` (its docstring is the manual), not a new scratch script.
Checks: `make check`, `make pc-check`, `git diff --check`, `make hygiene`, devicelint/formlint/xdeclcheck/extentlint over the range, `.venv/bin/python tools/routelint.py --range BASE HEAD` (no finding left), touched tool tests (update `tests/test_release_check.py` for every changed fact or retired id), the release check (all entries, run on the committed tip: a run over uncommitted changes proves nothing about a commit), every new press file replayed to its end, `tools/branchclash.py` (CONFLICT → revert, list file + branch){{extra_checks|}}. (No sanitizer run: it runs at the merge gate, user 2026-11-10.) No final suite of your own: heavy or long runs go through MJS on a committed revision (`tools/mjs/run.py`, MJS decides placement, no local fallback); the orchestrator tests the lane tip. No cards, RAM dumps, save states or disc data committed. Code commits before the docs commit.
Also: `.venv/bin/python -m pytest -q tests/test_release_check.py tests/test_functest_farm.py tests/test_pc_frame.py` on the final tree.
Last, with the report written: `.venv/bin/python tools/mjs/reportlint_job.py {{report}} --brief /home/chris/MML1/.team/briefs/{{id}}.md --wait` (reportlint as an MJS job) and settle every line it prints before the `STATUS:` line stays.

## Report
Summary (≤5 lines); start and end times; {{report_items|each leg (id, start card, end place, life, Zenny, weapon, energy); how far the chain got}}; Redux first differences (a comparison must reach the card's Continue, not stop on the title); PC fixes; changed files; every check line (the release check cited by its `results.json` path and the revision that file records); commits; review range `BASE..<tip>`; `Tested: <full sha of HEAD> (...; local test: lane tip, orchestrator)`; last line exactly `STATUS: DONE` or `STATUS: BLOCKED`.
