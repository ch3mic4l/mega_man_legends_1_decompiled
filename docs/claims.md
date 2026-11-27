# Claims

Who works on what, so two lanes do not take the same function. One line per claim: lane, scope, state. Update it in the
same commit that finishes or drops a claim. This file keeps the live rows only: open claims, and released ones until the next sweep (`tools/claimslint.py --archive`) moves them to the end of `docs/claims-archive.md` (append-only, every row that is over; m7-claimsarch1, 2026-11-27). Lane 3 is the PC port (`~/MML1-lane3`, branch `lane3`), the decomp lane is
`~/MML1-decomp` (branch `decomp`). The match lane (`~/MML1-match`, branch `match`) converts overlay functions (every overlay except st00) to byte-matching C, easiest first. Lane 4 is `~/MML1-lane4` (branch `lane4`): main, MATCHING only, easiest first. Lane 5 is `~/MML1-lane5` (branch `lane5`): the SHL overlays and SUPPORT (all their functions, a family whose copies are all there), then single functions of `st10`-`st17` (no copy in another stage overlay), MATCHING only, easiest first. Lane 6 is `~/MML1-lane6` (branch `lane6`): the overlays st18 to st1e, single functions only (no copies in other overlays), MATCHING only, easiest first.

| lane | scope | state |
|---|---|---|
| decomp | m7-claimsarch1 r1 (mml-m7-claimsarch1-r1): docs/claims.md (live rows only) and new docs/claims-archive.md; tools/claimslint.py, tools/namepreflight.py and the other claims readers (tools/autodecomp_farm.py, tools/check_hygiene.py, tools/orch/mergetip.sh, tools/rename.py, tools/reportlint.py, tools/orch/docunion.py as needed); their tests in tests/; docs/lane-rules.md, docs/lane-rules-naming.md, docs/commands.md, docs/team.md claims text | in progress |
