# m7-solsw59 r1: bounded MATCHING retries

Base: `3c69430867bcdab6420bfcbf159948317a40d3cb`, branch `solsw59`.
Outcome: **0 promoted / 3 fresh misses / 13 untried conversion forms**.
All 16 pool entries were measured and screened against earlier hard logs and
prior swarm records. Untried means no fresh body experiment after that screen.
All trial source edits were restored byte for byte. No compiler setting,
fixture, ABI, claim, name, or out-of-pool source change is retained.

## Measurement conventions

`make expected` generated the missing comparison objects. Initial sandbox
compiler failures produced no usable scores; successful legacy-compiler runs
used the approved execution outside that sandbox. Main `game.c` uses configured
`-G32 -O2`; `nearobj_slots.c` and the overlays use `-G0 -O2`. The only alternative
compiler setting measured was the brief's scratch-only `func_8001246C -G0`
approval. `func_80018534` is outside this pool and was not touched or measured.

The baseline census uses `tools/diff.py FUNC --nonmatching --unit UNIT` with the
unchanged linked ELF. For the two ASM entries this still compares assembly,
not a C draft: their nonzero figures are surrounding section/relocation drift.
Fresh edited-source comparisons use `--by-name`; normal-context probes compile
only the selected body as plain C, leaving other FUNCTIONAL guards unchanged.
Supplementary scratch comparisons use the unchanged base ELF to resolve
addresses; these are measurements, not fresh linked-byte-identity evidence.

## Priority ASM misses

### main func_8001246C (about 5 active minutes)

Read first: `hard-m7-maineleventh1.md`, `hard-m7-d1lane1.md`,
`hard-m7-lane4l.md`, and prior `hard-m7-solsw43.md`. The old out-of-bounds
pad/scalar aliases and a cursor walking beyond the exception-name array were
not repeated. The scratch draft represents the copied 192-byte kernel context
as two header words, a genuine 32-word register array and 14 special words.
The displayed registers stay in that register array; five trailing displays
read special words 0..4. The exception-name table is a separate 16-word object,
the two viewer cursors are a real two-element array, and caption entries have
their measured eight-byte layout. Display and button accesses use the existing
GameDB and PadState fields rather than neighbouring scalar aliases. Caption
iteration uses a record count, and the two exception-caption arms are complete.

| Draft / context | Lines | Score | C / expected bytes |
| --- | ---: | ---: | ---: |
| Structured registers, count-indexed captions; NON_MATCHING, configured -G32 | 124 | 4180 | 1236 / 1228 |
| Same draft; approved scratch -G0 | 124 | 4270 | 1240 / 1228 |
| Display-address singleton as its real scalar word; scratch -G0 | 130 | 5165 | 1244 / 1228 |
| Wide buffer selector, KUSEG kernel load, stable multi-field caption pointer; normal scratch -G0 | 133 | 4170 | 1208 / 1228 |
| Last form, supplementary base-ELF address resolution | 129 | 4150 | 1208 / 1228 |

The first form has the original 0x148 frame, but substantial addressing,
register and branch differences remain. The expanded caption-pointer form
instead has a 0x150 frame and different spills. Its caption pointer has genuine
multiple field uses; no one-use address device, unused frame pad or volatile
scheduler aid was introduced. A -G32 scalar-context control was also measured
(143 lines / 4720 / 1188 B), but its gp-relative singleton access is not an
admissible linked candidate. No compiler configuration or file cut was changed.
The draft's primitive-buffer address would need a named memmap entry before
any retention. ASM restored; no new FUNCTIONAL body.

### main func_80012A5C (about 2 active minutes)

Read first: `hard-m7-lane4h.md`, `hard-m7-mainfourteenth1.md`, and prior
`hard-m7-solsw43.md`. The fresh draft uses separate correctly typed cursors in
the word, halfword and byte branches, advancing by 2, 4 and 8 elements per
row. Every formatted value comes from its full-width source access; the m2c
byte narrowing of the first word is not used. The displayed address uses
PS1_A because it is itself output data. This is distinct from the previous
single union-row cursor experiment.

| Configured -G32 draft | Lines | Score | C / expected bytes |
| --- | ---: | ---: | ---: |
| Three typed cursors, switch and post-call local increments; NON_MATCHING | 56 | 1799 | 404 / 360 |
| Same form, normal scratch with base-ELF address resolution | 60 | 1819 | 404 / 360 |
| Advance local row and screen position before the formatting call; NON_MATCHING | 56 | 2469 | 404 / 360 |

The compiler adds a saved cursor register, biases the halfword/byte cursors and
changes the switch tree. Neither form improves the older two-line body.
Independently, the format literal would precede the retained D_80010000 rodata
blob; its required placement depends on func_8001246C becoming C. No section
attribute, data-byte workaround or new FUNCTIONAL body was added. ASM restored.

## Closest eligible fresh retry

### main func_800137D4 (about 1 active minute)

Read first: `hard-m7-swfix18.md`, `hard-m7-mainninth1.md`,
`hard-m7-mainretry3.md`, and prior `hard-m7-solsw9.md`. Earlier integer-head,
whole-table-record and ordinary row/index forms were not rerun alone. The fresh
combination names a const pointer to the actual 4096-word table rows after all
opaque update calls, reads the buffer selector, and uses that base for the
head and tail passed to the existing addPrims macro. No address survives a
call, no PS1_A/PS1_P round trip changes operand order, and no link macro changes.

Configured -G32, normal scratch: **8 lines / score 250 / 188 vs 188 B**, both
by-name and with supplementary base-ELF address resolution. This equals the
older ordinary row-form distance; the table-base/index register swap remains.
The 11-02 named-address-without-intervening-call ruling covers the form, but
there is no match. Original FUNCTIONAL body and fixture restored.

## Complete pool census

Lines and scores below are the initial whole-unit NON_MATCHING measurements.
No row changed tier; all unchanged source is at the base SHA above. Zero
conversion minutes for screened-only rows; approximately one minute or less
per row for measurement/history screening, separate from the fresh work above.

| Function / unit | Lines / score | C / expected bytes | Disposition / prior evidence |
| --- | ---: | ---: | --- |
| func_8001246C / main/game | ASM: 30 / 150 | original 1228 | Fresh miss above; D1 measurement retained no setting. |
| func_80012A5C / main/game | ASM: 9 / 45 | original 360 | Fresh miss above; rodata dependency remains. |
| func_80011C90 / main/game | 59 / 1934 | 620 / 628 | Untried: D1 volatile frame-count/file-cut blocker; mainfix1, mainretry3, prior solsw20/43. |
| Frame_vsync_cb / main/game | 7 / 340 | 36 / 40 | Untried: same D1 counter addressing; no compiler approval for this function. |
| func_80012BC4 / main/game | 29 / 1445 | 192 / 188 | Untried: TCB/gp allocation and reload; cursors, kernel-base forms and named initial status already measured in mainretry3 and prior solsw9. |
| func_800131FC / main/game | 7 / 35 | 112 / 112 | Untried: parked zero-index local remains refused; direct, task-pointer, const-table and goto forms already logged in mainretry1, retry3a and prior solsw9. |
| func_800133D8 / main/game | 9 / 345 | 52 / 64 | Untried: D1 absolute-store boundary; mainfix1/mainretry3, prior solsw20/43. |
| func_800137D4 / main/game | 13 / 275 | 188 / 188 | Fresh miss above; original restored. |
| func_80035508 / main/nearobj_slots | 0 / 0 | 232 / 232 | Untried: unused sxy[1] frame word without one covering original sibling; mainrule1/retry3a, prior solsw20/53. Byte identity does not remove the device. |
| func_80035724 / main/nearobj_slots | 17 / 1000 | 432 / 452 | Untried: unused frame pad plus branch-tail cross-jumping; mainrule1/mainretry3, prior solsw20/53. |
| func_8010AA28 / st03/forest_script_dialog | 32 / 1098 | 352 / 356 | Untried: matching early sub pointer has one store across calls; explicitly refused 11-02. Prior solsw52, stagesingle1/retry11b. |
| func_8010AB8C / st03/forest_script_dialog | 18 / 839 | 364 / 368 | Untried: same one-use sub-pointer D7; prior solsw52 and the same ruling. |
| func_80105DA0 / st12/walker_route_actor | 50 / 1073 | 440 / 472 | Untried: zero-turn arithmetic stays a device, outside the reused-mask exception; stagefam5/retry10b, prior solsw53/54. |
| func_80106F28 / st12/walker_route_actor | 44 / 1952 | 436 / 424 | Untried: typed route/narrow heading and reload forms already tried; stagefam5/retry7b. Latest family retry solsw54 did not close register/frame/store differences. |
| func_80103498 / st04/area_spawns_and_near_actors | 38 / 704 | 540 / 552 | Untried: wait-table address across opaque calls still D7/F354; 11-03 permits loads only. Prior solsw54, stagerule1 and retry7c. |
| func_8010787C / st17/scene_text_groups | 0 / 0 | 116 / 116 | Untried: +0x4E0 pointer across calls for one final pass; D7 unchanged, prior solsw49/54 and functd7. |

## Families outside this pool

The exact-family census was filtered by (unit, function), not function name
alone. In particular st1a func_80105DA0 is not the owned st12 function.
No family has a second member inside this pool. No copy was edited.

- main Frame_vsync_cb, 40 B: logo Logo_vsync_cb.
- st12 func_80105DA0, 472 B: st03 Stg_intro_step, st08 func_80108D18,
  st10 Stg_intro_step, st13 func_80110E1C, st1b Stg_intro_step.
- st12 func_80106F28, 424 B: st03 func_8011137C, st05 func_80123878,
  st06 func_8011FC94, st08 func_8010B0A0, st0c func_80109974,
  st19 func_8010B64C, st1b func_8010A380.
- st04 Stg_wander_pick, 552 B: st03 Stg_wander_pick, st05 Stg_wander_pick,
  st06 Stg_wander_pick, st08 Stg_wander_pick, st0a Stg_wander_pick,
  st0b Stg_wander_pick, st0c Stg_wander_pick, st0d Stg_wander_pick,
  st0f Stg_wander_pick, st10 Stg_wander_pick, st11 Stg_wander_pick,
  st12 Stg_wander_pick, st13 Stg_wander_pick, st19 Stg_wander_pick,
  st1a Stg_wander_pick, st1b Stg_wander_pick, st1c Stg_wander_pick.
- st17 St17_timed_paired_script_actor_update, 116 B: st06 St06_table_cue_actor_update, st0b St0b_variant_script_actor_update,
  st0b St0b_script_actor_A570_update, st0b St0b_lake_cued_actor_update, st17 St17_group_0B_actor_update.

No uncertain form is proposed as MATCHING and no new ruling question remains.
No function finished in a new tier, so there is no fixture retirement or naming
pass. No permuter, farm suite or local pc-test ran. Final checks and the tested
revision are recorded in `.team/m7-solsw59-report.md`.
