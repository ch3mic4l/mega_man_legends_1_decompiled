# Lane rules: route (routes, cards, press files, release entries, the release check, PC timing)

Read by a route, card, press-file or release-check task (index: `docs/lane-rules-functions.md`). `CLAUDE.md` and "Coder rules" in
`docs/lane-rules.md` still apply. Each rule is tagged `[ID]`; its reason, date and full old wording are under `### ID` in
`docs/lane-rules-history.md` (not read by tasks; where a line here is unclear, that wording decides).

**Before the report** [R1] (a range that adds or changes a release entry or a press file):
- Run `.venv/bin/python tools/routelint.py --range BASE HEAD --report REPORT` until it prints no finding (`--fix` writes the
  `# Inherited forges:` header lines; the end check and the frames bound are yours to fix).
- After a change to a chain link run `.venv/bin/python tools/pc/chain_table.py --write` (the table in `docs/playthrough/README.md` is
  generated). It never resolves a conflict (exit 2, `--check` 1): take one side of the README whole (`git checkout --ours|--theirs --
  docs/playthrough/README.md`), put the other side's prose back by hand, rerun `--write`. Open and unknown joins' owners:
  `config/release_chain_table.yaml`.

**State identity** [R3] (old name "Route rules: state identity"; binds reviews too):
- A re-rooted card's state may differ from the card it replaces only in life, the save pass and `rand_calls` (never saved; each leg is a
  new process), and only when every child leg replays identically (release check green at the tested tip).
- The live stage-piece wear `pieces` may differ too when the saved piece bytes match and every child replays:
  `tools/statecmp.py state ... --cards OLD.mcd NEW.mcd --children RESULTS.json --card ID` checks both.
- Every other field (place, Zenny, items, weapon, flags, chapter, ...) must match: restore it or ask; never accept it in the report.

**Accepted train reference** [R3a] (user 2026-11-27, m7-cdphase7). For the charged
train family, cdphase6's `engine-window1/v023 -> post1/v001 -> key1/v000 ->
exit2/v000` continuation is the accepted reference endpoint (Zenny 548 instead
of 318, plus its other saved-state differences recorded in `docs/pc-p9.md`).
This specific reference change does not waive PC/Redux comparisons, child
replays, milestone facts or tolerances. The route remains pending validation;
R4's default changes only with the complete passing charged release chain.

**Clear-card live fields** [R3b] (user 2026-12-01 20:2x, CC4-Q1 (a); m7-cdcharge5). On the charged
`card-lake-earned-mb-street3-clear` card only, `cd` (the boot-relative CD counter), `msg` and `txt` (the message box's state at
the save) may differ from the committed card: they are live and never replayed (nothing starts from that card). Its place and every
other field must still match (R3, R3a). It waives no child replay, milestone fact or comparison. Narrow: no other card, and no
change to `tools/statecmp.py`'s default allow list; a report shows `statecmp.py state ... --allow hp,pass,rand_calls,cd,msg,txt`
(plus R3a's `zenny_raw`) for this card.

**Route searches** [R2]: use `tools/pc/routesearch.py` (sweeps, the branch-before-each-hit climb, beams, ranking, listing hits,
cutting a press file), never a new script; your part is one `SPEC.json` (`cmd` runner and `score`). Read `OUT/summary.tsv` with `head`;
its manual is `sed -n 1,50p tools/pc/routesearch.py`. A search it cannot express: say which in the report.

**PC timing and the frozen route model** [R4]:
- `pc_game --cd-timing cpu` is the default. The vblank period stays 150 ticks. Acknowledged deviations until a real-console measurement
  or fractional drive time: Clozer's one-pass-late CD finish 11, cdlag2's CD finish 24, A2 pass 82 (`Game_work` +0x1B8/+0x1B9 one pass
  early). No other row may get worse.
- The `--cd-timing cpu` model is **frozen for the 1.0 routes**: a change needs the orchestrator's go, and the lane making it runs
  `make release-check` and names every route that moved. Every committed press file (`config/pc_play_*.press`) ends at a release-check
  milestone.
