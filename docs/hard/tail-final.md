# TAILPLAN final report: what is left of the FUNCTIONAL tail

**The FUNCTIONAL tail is finished** (m7-tailclose1, 2026-12-18), in TAILPLAN-Q1's sense (A5, B (iii): a function with no C form
that rebuilds its bytes stays FUNCTIONAL with its test, and that is finished). Every function of the game is decompiled to C:
10,025 of 10,025. 10,003 of them (99.78%) rebuild the PS1's bytes; 22 (32,292 B, 1.34% of the code bytes) stay FUNCTIONAL, each
final: its C behaves the same and has an equivalence test, the PS1 build keeps its original assembly, and no log names a
lever that nobody tried. Nothing is a candidate and nothing is open. This file gives the measured totals and names each of
the 52 functions that were FUNCTIONAL at the closing report, with its end state. The inventory it closes is the
[tail census](tail-census.md); decisions per row live in [`docs/hard.md`](../hard.md).

The 22 final functions, by the reason they stay (rows below; all reopen only on new evidence about the object, the call or the
exact access, or on a user ruling):

| Reason | Functions | Rows | Bytes |
|---|---|---:|---:|
| Far from the target and very large; closed by the user's ruling (TAILPLAN-Q2 adj. 1) | F075 `Map_part_collide`, F118 `Nearobj_pair_collide`, F247 `Support_draw_weapon_list` | 3 | 14,512 |
| The exact address form is reachable only through new `absolute_externs`, the route the user excluded (F032-Q1 (b), TAILPLAN-Q1's NOT list) | F022 `Cd_read_buffer_start`, F023 `Cd_state_read_range`, F024 `Cd_state_read_chunks`, F032 `Backdrop_draw_layers` | 4 | 5,472 |
| The named lever was tried and did not match | F241 `Stg_spawn_pass_nodes` (m7-exitshape241), F109 `Model_block_draw` (m7-colourlife109) | 2 | 2,232 |
| No C form found: the hand rounds and the permuter sweep are done and no log names a lever left (register choice, scheduling or address form; each row gives its obstacle) | F017 `Load_screen_spin_step`, F018 `Load_screen_close_ring`, F020 `Sound_init`, F021 `Sound_mixer_step`, F062 `StgFx_step_effect`, F094 `Hud_draw_weapon_gauge`, F134 `Stg_scene_phase_step`, F139 `St03_step_area_2_scene_select`, F215 `St17_draw_sphere_quads`, F217 `St19_step_aim_release_child` | 10 | 7,484 |
| The halfword endpoint argument form breaks a MATCHING helper (one round, sparkabi1; three copies of one function) | F194, F208, F232 `Stg_fx_sparks_update` | 3 | 2,592 |
| **Total** | | **22** | **32,292** |

One choice stays visible. Two rows had a measured byte-exact form behind `absolute_externs` (a per-symbol compiler setting in
`config/compilers.yaml`), the one route the user excluded: **F032 `Backdrop_draw_layers`** (174 -> 0 lines with three more
absolute externs, [fableswarm2](hard-m7-fableswarm2.md#f032-main-backdrop_draw_layers-1320-b-worker-w2-stays-functional)) and **F116 `Nearobj_collide_pairs`** (its first logged form,
[opusswarm2](hard-m7-opusswarm2.md#f116-main-nearobj_collide_pairs-416-b-worker-w2)). F116 found another form (an alias of `Nearobj_count` in its PS1 arm) and is done as
PS1-exact without that route. F032 found none and is final; F022, F023 and F024 stop at the same route. All four reopen only on a
user ruling that admits new absolute externs.

How the 52 rows of the closing report (m7-tailreport1, 2026-12-17, at mml1-1.0 `de3bee2fa3`; user rulings TAILPLAN-Q1 and
TAILPLAN-Q2 (a) with the stopping rule, 2026-12-16/17) ended:

- **1 MATCHING:** F227 `Stg_step_scaled_motion` (m7-halfpair227, [hard-m7-halfpair227.md](hard-m7-halfpair227.md)), the lever the
  fix round m7-tailreport1fix1 found open.
- **29 PS1-exact** (16,224 B): each had a known exact form that a rule refuses. The user answered ZERODIFF-Q1 (b) with (a) for
  all 29 (2026-12-17); m7-ps1exact6 (9 rows, 6,212 B), m7-ps1exact7 (9 rows, 3,784 B) and m7-ps1exact8 (11 rows, 6,228 B) landed
  every one ([P21]: the exact C in the PS1 arm, the FUNCTIONAL C and its test kept for the PC). None stopped.
- **22 FUNCTIONAL, final** (32,292 B): the 19 of the fix round, and F241, F109 and F032 since m7-tailfinal2 (the levers named for
  F241 and F109 were tried without a match: 18 exit-shape forms, [hard-m7-exitshape241.md](hard-m7-exitshape241.md); the colour
  sampled once per list and 36 forms, [hard-m7-colourlife109.md](hard-m7-colourlife109.md)).
- The permuter sweep perm-hard 2 is complete: 90 of 90 seeds done, 0 hits (the last, F109 seed 6, scored 31423: search job
  `261217-175555-e82c3c`).

## Totals at the original measurement

Measured by `tools/progress.py --version us` at `c82a240e08` (MJS `261218-032915-835085`). That revision is the mml1-1.0 tip this
file's branch merged before m7-tailclose1's edits (it holds m7-halfpair227, m7-tailfinal2 and m7-ps1exact6/7/8); the task's own
commits change documents and one docstring of `tools/progress.py`, nothing the tool counts.
MATCHING is plain byte-identical C. FAKEMATCH marks a style device in byte-identical C. PS1-exact ([P21]) uses byte-identical
PS1 C and retains the PC test. The hand-written assembly tier (TAIL-Q2b) keeps the original assembly on the PS1 and has C for
the PC. FUNCTIONAL is C that behaves the same (each with an equivalence test) but does not rebuild the same bytes. No function is
left as assembly only.

| Category | asm | FUNCTIONAL | MATCHING | FAKEMATCH | PS1-exact | hand asm | Total | FUNCTIONAL B | MATCHING B | FAKEMATCH B | PS1-exact B | hand asm B | Total B |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| main | 0 | 13 | 1,016 | 88 | 19 | 11 | 1,147 | 23,040 | 252,708 | 68,916 | 11,824 | 592 | 357,080 |
| logo | 0 | 0 | 33 | 0 | 1 | 0 | 34 | 0 | 7,260 | 0 | 480 | 0 | 7,740 |
| stage overlays | 0 | 8 | 8,353 | 317 | 32 | 0 | 8,710 | 6,332 | 1,836,524 | 135,548 | 20,252 | 0 | 1,998,656 |
| shell overlays | 0 | 0 | 81 | 9 | 2 | 0 | 92 | 0 | 21,604 | 3,088 | 1,348 | 0 | 26,040 |
| support overlay | 0 | 1 | 39 | 2 | 0 | 0 | 42 | 2,920 | 11,520 | 1,272 | 0 | 0 | 15,712 |
| **Total** | **0** | **22** | **9,522** | **416** | **54** | **11** | **10,025** | **32,292** | **2,129,616** | **208,824** | **33,904** | **592** | **2,405,228** |

| Share | Functions | Bytes |
|---|---:|---:|
| Decompiled to C (every state but asm) | 10,025 of 10,025 (100%) | 2,405,228 of 2,405,228 (100%) |
| Byte-identical on the PS1, the hand-written tier counted as done (MATCHING + FAKEMATCH + PS1-exact + hand asm) | 10,003 (99.78%) | 2,372,936 (98.66%) |
| The tool's own `%` column (MATCHING + FAKEMATCH + PS1-exact; the hand-written tier not credited) | 9,992 (99.67%) | 2,372,344 (98.63%) |
| Plain MATCHING only | 9,522 (94.98%) | 2,129,616 (88.54%) |
| FUNCTIONAL (all final) | 22 (0.22%) | 32,292 (1.34%) |

These are the figures the plan review expected for the close with no PS1-exact stop (MATCHING 9,522 / FAKEMATCH 416 /
PS1-exact 54 / hand tier 11 / FUNCTIONAL 22): no difference. The 22 FUNCTIONAL of the tool (main 13, stage overlays 8, support 1)
are the 22 final rows below (the same split and the same 32,292 B, counted from the rows by script).

The whole disc still rebuilds byte-identically (`make check`): a FUNCTIONAL function's C is compiled only into the PC build,
and the PS1 build keeps that function's original assembly.

## Disposition of the 52 functions that were FUNCTIONAL at closure

One row per function, 49,220 expected bytes in all (B is the expected symbol size; the sum of the rows). Class is the census
class. "perm-hard 2" is TAILPLAN-Q1's permuter sweep (6 seeds per function, each an MJS job of at most 1,800 s; a score is the
permuter's own, 0 = a hit, not a line count; job ids per seed: [census, sweep results](tail-census.md#perm-hard-round-2-results-m7-tailreport1)).
No seed of any function scored 0.

Each Status cell says what the row is now:
- **final**: FUNCTIONAL for good under the stopping rule (TAILPLAN-Q2 (a)): no untried lever is named in any log.
- **done: PS1EXACT(rule)** with a commit: the row had a known exact form that the named rule refuses for MATCHING and FAKEMATCH;
  it landed as PS1-exact ([P21], ZERODIFF-Q1 (b) answered (a), 2026-12-17). The commit is the one on mml1-1.0; "lane commit" is
  the same change on the lane that wrote it (the hand merge of the three lanes replayed them).
- **done: MATCHING**: F227.

| Status | Rows | Bytes |
|---|---:|---:|
| final (FUNCTIONAL) | 22 | 32,292 |
| done, PS1-exact (m7-ps1exact6: F006, F025, F057, F060, F104, F114, F116, F117, F121) | 9 | 6,212 |
| done, PS1-exact (m7-ps1exact7: F001, F087, F097, F098, F100, F131, F135, F146, F152) | 9 | 3,784 |
| done, PS1-exact (m7-ps1exact8: F161, F165, F174, F177, F182, F189, F210, F213, F229, F230, F234) | 11 | 6,228 |
| done, MATCHING (m7-halfpair227: F227) | 1 | 704 |
| candidate or open | 0 | 0 |
| **Total** | **52** | **49,220** |

| ID | Unit | Function | B | Class | Best evidence | Original obstacle | Status | Cites |
|---|---|---|---:|---|---|---|---|---|
| F001 | `logo/main_80011A64` | `Logo_fade_setup` | 480 | EXT | 11 differing lines (census) | Two word stores cross separate globals with no owning object; the record experiment (0 lines) shrinks the neighbours (demotion forbidden) and is a setup-only overlapping view [P5]; byte-reset order gives 10 lines at 496/480 B. | done: PS1EXACT(M27 wide-store) `ab74ea4597` (lane commit `b04f2914cd`) | [fnlstage11](hard-m7-fnlstage11.md#stage-functional-pass-11), [nearretry4](hard-m7-nearretry4.md#near-row-retries-d) |
| F006 | `main/game_states` | `Screen_curtain_draw` | 324 | EXT | 74 differing lines (census) | F006-Q1 kept this FUNCTIONAL on 2026-12-05. The typed member costs 36 lines and a second declaration fails FP7-Q1. The PS1 arm uses the byte-identical x4 form from m7-mainshape1, with a scalar buffer alias and a halfword index at `Game_work` +8 ([P5]). | done: `PS1EXACT(P5 / F006-Q1)`, two arms (m7-ps1exact6, ZERODIFF-Q1 (b), `d57d68301d` (lane commit `c001893748`)) | [fablepass13](hard-m7-fablepass13.md#f006-screen_curtain_draw) |
| F017 | `main/cd_loader` | `Load_screen_spin_step` | 796 | REG | 151 differing lines (census) | One round (ringlife1): the spin step's db placement found no size match; no untried lever. | **final** | [ringlife1](hard-m7-ringlife1.md) |
| F018 | `main/cd_loader` | `Load_screen_close_ring` | 1624 | REG | 113 differing lines (census) | One round (clsring1 + ringlife1): the better FUNCTIONAL body (70 -> 34 differing lines at the exact 1,624 B) landed; no match, no untried lever. | **final** | [ringlife1](hard-m7-ringlife1.md), [clsring1](hard-m7-clsring1.md) |
| F020 | `main/cd_loader` | `Sound_init` | 436 | SET | 40 differing lines (census); perm-hard 2: best 130 (6 of 6 seeds done; seeds 130 / 130 / 130 / 130 / 130 / 130) | Three linked lines left at size (hardhand7); one hand round (handround2, 29 new forms) no match; perm-hard 2 seeds 1 to 6 done, best 130. | **final** | [hardhand7](hard-m7-hardhand7.md#disposition), [handround2](hard-m7-handround2.md) |
| F021 | `main/cd_loader` | `Sound_mixer_step` | 1024 | REG | 52 differing lines (census); perm-hard 2: best 110 (6 of 6 seeds done; seeds 110 / 110 / 110 / 110 / 110 / 110) | One hand round (handround3) no legal match (best 23 lines at size); the 11-line form needs an overlapping column [M1]; perm-hard 2 seeds 1 to 6 done, best 110. | **final** | [handround3](hard-m7-handround3.md), [hardhand2](hard-m7-hardhand2.md#sound_mixer_step) |
| F022 | `main/cd_loader` | `Cd_read_buffer_start` | 228 | ADDR | 32 differing lines (census) | One round (cdcall1, census lever 4): no match; the per-call rebuild of `&Cd_result` is reachable only through the refused `absolute_externs` route (F032-Q1 (b)). | **final** | [cdcall1](hard-m7-cdcall1.md) |
| F023 | `main/cd_loader` | `Cd_state_read_range` | 688 | ADDR | 53 differing lines (census) | As F022 (cdcall1). | **final** | [cdcall1](hard-m7-cdcall1.md) |
| F024 | `main/cd_loader` | `Cd_state_read_chunks` | 3236 | ADDR | 233 differing lines (census) | As F022 (cdcall1). | **final** | [cdcall1](hard-m7-cdcall1.md) |
| F025 | `main/cd_loader` | `Cd_supervise` | 336 | EXT | 36 differing lines (census) | The matching scalar extern changes the real array extent [M6]. The PS1 arm uses [two array aliases](hard-m7-fnlmain8-variants.md#cds-firstsecond-two-aliases) to reload `Cd_result` for both calls (FM8-R R1). | done: `PS1EXACT(FM8-R R1 / M6)`, two arms (m7-ps1exact6, ZERODIFF-Q1 (b), `4e2a94b0e5` (lane commit `417ed20eea`)) | [fnlmain4](hard-m7-fnlmain4.md#findings-in-inventory-order), [promo5](hard-m7-promo5.md#read-no-new-idea-kept-as-their-newest-rows) |
| F032 | `main/world_draw` | `Backdrop_draw_layers` | 1320 | ADDR | best plain form 163 lines at 1,316 B (bdlayers1); floor without the refused route 35 lines at 1,324 B (fablepass9, body not kept); perm-hard 2: best 3792 (6 of 6 seeds done; seeds 4213 / 3816 / 4213 / 3869 / 3792 / 4213) | The shared `[]` base addresses change the saved-register set; the last 38 lines go only with the refused `absolute_externs` route (F032-Q1 (b)). | **final** (TAILPLAN-Q1: a hand attempt only on what the sweep brings back close; this row came back far, so none was spent). Not a candidate although a byte-exact form was measured (174 -> 0, `make check` green in a job tree, with three more `absolute_externs`: [fableswarm2](hard-m7-fableswarm2.md#f032-main-backdrop_draw_layers-1320-b-worker-w2-stays-functional)): the user refused that route twice (F032-Q1 (b), 2026-12-07; TAILPLAN-Q1's NOT list, 2026-12-16), and the exact body text was not kept ([bdlayers1](hard-m7-bdlayers1.md#result), [L69](hard-m7-bdlayers1.md#where-it-stands)). The one lever a log names ([bdlayers1](hard-m7-bdlayers1.md#where-it-stands)) cannot remove the last 38 lines, so it could only give a better FUNCTIONAL body. Reopens only on a user ruling that admits new absolute externs | [bdlayers1](hard-m7-bdlayers1.md#where-it-stands), [fableswarm2](hard-m7-fableswarm2.md#f032-main-backdrop_draw_layers-1320-b-worker-w2-stays-functional) |
| F057 | `main/camera` | `Camera_build_orbit_matrix` | 880 | EXT | 40 differing lines (census) | Private linked MATCH 880/880 B with an asm-label alias of `Camera_position_block` (`D_800A39F0`) and the `[0]` store reordered; asm-label aliases refused (FM8-R R1, user 2026-11-30); closerows3's round (two F1 forms) no match. | done: `PS1EXACT(FM8-R R1)`, two arms (m7-ps1exact6, ZERODIFF-Q1 (b), `c6f43ec1ba` (lane commit `84f3194e8c`)) | [fnlmain8](hard-m7-fnlmain8.md#main-functional-pass-8-m7-fnlmain8-second-attempt-after-fnlmain7), [fnlmain8 FM8-R](hard-m7-fnlmain8.md#ruling-proposals-ruled-user-2026-11-30-fm8-r), [closerows3](hard-m7-closerows3.md#hard-m7-closerows3-one-hand-round-on-five-close-census-rows-tailplan-q1) |
| F060 | `main/camera` | `Stage_idx_apply_choices` | 1068 | SET | 57 differing lines (census); perm-hard 2: best 511 (6 of 6 seeds done; seeds 745 / 713 / 745 / 713 / 713 / 511) | The doubled `do { } while (0)` around `k += 16` gives the exact form, refused under F060-Q1 (b); one hand round (handround3) best legal 56 lines at size. | done: `PS1EXACT(M1 F060-Q1 / P5)`, two arms (m7-ps1exact6, ZERODIFF-Q1 (b), `dbc09262f5` (lane commit `b550ea87a8`)) | [f060fm1](hard-m7-f060fm1.md#byte-identical-forms-not-committed), [handround3](hard-m7-handround3.md) |
| F062 | `main/stage_fx` | `StgFx_step_effect` | 592 | ADDR | 7 lines at 592 / 592 B; one hand round (handround1): no new legal form; perm-hard 2: best none better than the start (6 of 6 seeds done; seeds none / none / none / none / none / none) | The first `D_800B5338` update is by symbol in the target: cc1 emits that only for a scalar declaration of a word this file declares as a record (an absolute extern or the refused second alias); the halving register is a local-alloc tie the searches did not move. | **final** (sweep and hand round done, no lever left) | [handround1](hard-m7-handround1.md#f062-stgfx_step_effect-main), [stgfxshape1](hard-m7-stgfxshape1.md#result), [opusswarm2](hard-m7-opusswarm2.md#f062-main-stgfx_step_effect-592-b-worker-w5) |
| F075 | `main/collide_moji_hud` | `Map_part_collide` | 9532 | FRAME | 1707 differing lines (census) | FINAL NOW (TAILPLAN-Q2 adj. 1): far off (1,707 lines, -468 B) and very large; the 654-line form depends on dead work and still misses size. partcoll1's next step (a `-da` dump of the first block, [L72](hard-m7-partcoll1.md#still-open-unchanged-from-fableswarm1)) is closed by that ruling, not by a trial. | **final** (by the user's ruling) | [partcoll1](hard-m7-partcoll1.md#permuter-m7-partcoll1fix1) |
| F087 | `main/collide_moji_hud` | `Moji_cmd_call_selected` | 112 | CALL | 11 differing lines (census) | Byte-identical only with `func_8001DA8C` declared with a result; the callee is `void` and none of 591 calls reads one ([M11]/[P5]). | done: PS1EXACT(M11/P5 incompatible-call, bound-overrun) `834c7b6ad9` (lane commit `5bfdfb13aa`) | [closerows2](hard-m7-closerows2.md) |
| F094 | `main/collide_moji_hud` | `Hud_draw_weapon_gauge` | 520 | ADDR | 38 lines, -4 B; one hand round (handround2, 18 new forms): no match; perm-hard 2: best 412 (6 of 6 seeds done; seeds 717 / 412 / 713 / 713 / 713 / 713) | `Weapon_slot_stat_tables` is folded into the low half and 0x7fff comes late; the real loop hoists too much; `volatile` is not allowed (TAILPLAN-Q1). | **final** (sweep and hand round done, no lever left) | [handround2](hard-m7-handround2.md#f094--maincollide_moji_hud--hud_draw_weapon_gauge), [fbmain2](hard-m7-fbmain2.md#f094-hud_draw_weapon_gauge-520-b-frame-0x38) |
| F097 | `main/start_menu` | `Start_strip_digits_draw` | 240 | RED | 60 differing lines (census) | The only matching form (S14) recomputes the loop count, closed by LOOP-Q1 (c) [M16]; no form without it reaches the target's five movables; 21 forms + catPrimLen measured. | done: PS1EXACT(M16) `1f30ff9087` (lane commit `4f1426c062`) | [loopthresh1](hard-m7-loopthresh1.md#why-loopcs-movable-threshold-measured), [fnlmain8](hard-m7-fnlmain8.md#main-functional-pass-8-m7-fnlmain8-second-attempt-after-fnlmain7) |
| F098 | `main/start_menu` | `Start_pair_digits_draw` | 236 | RED | 53 differing lines (census) | As F097 (P14 needs the same refused recompute); 22 forms + 10 measured variants. | done: PS1EXACT(M16) `1f30ff9087` (lane commit `4f1426c062`) | [loopthresh1](hard-m7-loopthresh1.md#why-loopcs-movable-threshold-measured), [fnlmain8](hard-m7-fnlmain8.md#main-functional-pass-8-m7-fnlmain8-second-attempt-after-fnlmain7) |
| F100 | `main/memcard_save` | `Score_records_init` | 396 | EXT | 79 differing lines (census) | Form (e) of cgen1b: `a` and `zero` typed, `b` and `c` through a flat word index over the `Rec16` records (`((u32 *)D_800C1B94)[i * 4 + 1]` / `[i * 4 + 2]`), loop 2 in the target's store order: MATCH, `make check` green, whole-build byte identity; refused as a cast word view across typed records ([M34], the 11-03/11-04 cast-word rulings). Best admitted typed form 34 lines (seven more 42, permuter `4qt5e47i` no hit). Moved from Final after the tailfinal1 review (P2, m7-tailfinal1fix1). | done: PS1EXACT(M34) `50eb1425fd` (lane commit `e73032e546`) | [cgen1b](hard-m7-cgen1b.md#m7-cgen1b-r1-codegen-census-retries-functriage1-blocker-class-codegen--codegenptrorder), [cgen1b ruling](hard-m7-cgen1b.md#m7-cgen1b-r2-review-fixes), [fablepass3](hard-m7-fablepass3.md#fable-pass-3-m7-fablepass3-batch-310-of-the-functional-rows-21-100-lines-off), [fnlcensus1](hard-m7-fnlcensus1.md#recorded-refused-exact-forms) |
| F104 | `main/model_tables` | `Effect_draw_queued_sprites` | 1172 | SEQ | 75 differing lines (census) | The byte-identical body needs three `PS1_RESIDUE` reads of unset locals; FP5-Q5 answered (c) keep FUNCTIONAL (user 2026-12-01); all 32 GTE wait subsets gave the same result. | done: `PS1EXACT(FP5-Q5 / P5 unset-local)`, two arms (m7-ps1exact6, ZERODIFF-Q1 (b), `d091ab334a` (lane commit `dd09cbca56`), layout tag `6bbd5bf709` (lane commit `a51079b52d`)) | [fablepass5](hard-m7-fablepass5.md#questions-for-the-user), [gtewait1](hard-m7-gtewait1.md#m7-gtewait1-r1-the-gte-one-statement-lever-on-five-functional-mesh--model-draw-functions-fsw1-w6) |
| F109 | `main/actor_math` | `Model_block_draw` | 984 | SCHED | the body since m7-colourlife109 (colour sampled once per list): 215 lines at 992 B against the 984 B target, score 12652; its 36 forms (six set-up orders x three command spellings x two loop forms): 213 to 217 lines at 992 or 1,000 B, none byte-identical; the per-face body before it: 214 lines at 992 B, score 14197; 896 hand combinations on that older body (modelblkshape1): best 185 lines at 992 B, 189 at the exact 984 B; perm-hard 2: best 28477 (6 of 6 seeds done; seeds 29569 / 28477 / 29569 / 31472 / 28477 / 31423) | The GTE transfer waits and depth slots: no exact-size form keeps the AVSZ waits. | **final**: the one named lever ([modelblkshape1](hard-m7-modelblkshape1.md#colour-transfer-slots-and-searches), the colour lifetime under a packet that overlaps the scratch colour word) was tried by m7-colourlife109: the overlap fixture showed the colour is sampled once per list (the PC body was fixed to that), and none of 36 forms is byte-identical. Reopens only on new evidence about the object, the call or the exact access, or a user ruling (the stopping rule) | [colourlife109](hard-m7-colourlife109.md), [modelblkshape1](hard-m7-modelblkshape1.md#colour-transfer-slots-and-searches), [modelblkshape1 lever](hard-m7-modelblkshape1.md#colour-transfer-slots-and-searches) |
| F114 | `main/pool_bearing` | `Pool_flush_pending_frees` | 328 | EXT | 42 differing lines (census) | Matches only with scalar asm-label aliases over array storage (FM8-R R1 refused, [M6]/[P5]). | done: `PS1EXACT(FM8-R R1/M6)`, two arms (m7-ps1exact6, ZERODIFF-Q1 (b), `90200ce59f` (lane commit `0c98ba6664`)) | [fnlmain8](hard-m7-fnlmain8.md#main-functional-pass-8-m7-fnlmain8-second-attempt-after-fnlmain7) |
| F116 | `main/nearobj_collide` | `Nearobj_collide_pairs` | 416 | ABI | 51 differing lines (census) | The PS1 arm calls F118 with two indices, reads the timer through the split macro and checks the flags and masked link XOR. Clearing through an alias of `Nearobj_count` avoids the earlier `absolute_externs` change. The PC retains the third argument. | done: `PS1EXACT(M11 / M10 / P5 / FM8-R R1)`, two arms (m7-ps1exact6, ZERODIFF-Q1 (b), `908b847afa` (lane commit `d0407d1372`), ID mask `96b781cc92` (lane commit `85342269f4`)) | [opusswarm2](hard-m7-opusswarm2.md#f116-main-nearobj_collide_pairs-416-b-worker-w2), [fp6sa1](hard-m7-fp6sa1.md#further-rows-that-hold-the-address-by-number) |
| F117 | `main/nearobj_collide` | `Nearobj_pick_screen_centre` | 1444 | REG | 56 differing lines (census); perm-hard 2: best 11278 (6 of 6 seeds done; seeds 11427 / 11404 / 11278 / 11278 / 11278 / 11278) | `16_for_u32_plarr`: 0 real differences at 1,444 B, but only with the refused `__asm__` alias extern over `D_800B51B0` (or a shared retype); one hand round (handround3) ties at 40 lines; perm-hard 2 done. | done: `PS1EXACT(FM8-R R1 / D7)`, two arms (m7-ps1exact6, ZERODIFF-Q1 (b), `fc301b7cee` (lane commit `3af4e7b740`)) | [nearobj1](hard-m7-nearobj1.md#m7-nearobj1-r1-f117-nearobj_pick_screen_centre-srcmainnearobj_collidec-1444-b), [handround3](hard-m7-handround3.md) |
| F118 | `main/nearobj_collide` | `Nearobj_pair_collide` | 2060 | ABI | 363 differing lines (census) | FINAL NOW (TAILPLAN-Q2 adj. 1): 363 lines, +300 B; the endpoint persists from the prior call and a zeroed residue breaks PC behaviour. | **final** | [opusswarm2](hard-m7-opusswarm2.md#f118-main-nearobj_pair_collide-2060-b-worker-w2) |
| F121 | `main/fog_chase` | `Actor_test_pool_room` | 244 | EXT | 38 differing lines (census) | Private linked MATCH 244 B with four word aliases over the count bytes and a typed pool alias (FM8-R R1, refused); closerows3's `wordsyms-offset` 42 lines. | done: `PS1EXACT(FM8-R R1)`, two arms (m7-ps1exact6, ZERODIFF-Q1 (b), `c905b40eed` (lane commit `085cd0c2c7`)) | [fnlmain8](hard-m7-fnlmain8.md#main-functional-pass-8-m7-fnlmain8-second-attempt-after-fnlmain7), [closerows3](hard-m7-closerows3.md#hard-m7-closerows3-one-hand-round-on-five-close-census-rows-tailplan-q1) |
| F131 | `st00/ruin_objects` | `Stg_scaling_object_init` | 224 | SEQ | 4 differing lines (census) | Moving the f08 read above independent stores reached zero; the retention ruling refuses that reorder [M26]. closerows1 recorded it as "final: no untried lever". | done: PS1EXACT(M26) `98acbbe291` (lane commit `52907e5759`) | [closerows1](hard-m7-closerows1.md), [neonmatch1](hard-m7-neonmatch1.md#st00-stg_scaling_object_init-the-neon-statement-order-m7-neonmatch1) |
| F134 | `st02/opening_flight_scene` | `Stg_scene_phase_step` | 360 | SET | 10 lines at 360 / 360 B; one hand round (handround1, 16 forms): best ties at 10 lines; perm-hard 2: best 300 (6 of 6 seeds done; seeds 300 / 370 / 370 / 370 / 370 / 300) | sched places the accum load after the first display store whatever the source order; the uninitialized pointer seed that moves it fails [P5]. | **final** (sweep and hand round done, no lever left) | [handround1](hard-m7-handround1.md#f134-stg_scene_phase_step-st02), [hardhand6](hard-m7-hardhand6.md#stg_scene_phase_step) |
| F135 | `st02/opening_flight_scene` | `Stg_scene_step_start` | 792 | ABI | 42 differing lines (census) | Admitted forms stop at 3 lines (796/792 B); 0 needs the stale third argument of `Cd_enqueue_2`, kept out by F135-Q1 (b) [M7]/[P5]. | done: PS1EXACT(M7/P5 incompatible-call) `c77f2e80d1` (lane commit `b71df38ef3`) | [fableswarm2](hard-m7-fableswarm2.md#f135-st02-stg_scene_step_start-792-b-worker-w6-stays-functional) |
| F139 | `st03/area_spawns_and_forest_scenes` | `St03_step_area_2_scene_select` | 724 | ADDR | 37 differing lines (census); perm-hard 2: best 329 (6 of 6 seeds done; seeds 450 / 450 / 450 / 450 / 329 / 350) | One hand round (handround2, 22 new forms) no match, the word save and restore kept; perm-hard 2 seeds 1 to 6 done, best 329. | **final** | [handround2](hard-m7-handround2.md), [fbxarg1](hard-m7-fbxarg1.md#finding-l2-does-not-reproduce-asm-fact-2) |
| F146 | `st05/leashed_route_actors` | `Stg_init_support_choice_actor` | 324 | COPY | 27 differing lines (census) | Byte-identical with the direct struct assignment and no snapshot local: the overlap-safe snapshot dropped ([P5]); closerows3 fix round: no untried lever. | done: PS1EXACT(P5 overlap) `eaaf7974ca` (lane commit `fe2a0d56a7`) | [closerows3](hard-m7-closerows3.md#hard-m7-closerows3-one-hand-round-on-five-close-census-rows-tailplan-q1) |
| F152 | `st05/stage_objects` | `Stg_hit_spin_step` | 980 | SEQ | 8 differing lines (census) | 23 -> 0 only with an unruled device: the comma plus parked zero (lacks a P5 ruling); cancelling arithmetic, the other route to the zero updates, is refused by D2; best admitted form 2 lines. Added after the closerows1 review (P3, orchestrator 2026-12-17 02:0x). | done: PS1EXACT(M1 D2) `1db6aaab0f` (lane commit `91578c5a27`) | [fableswarm2](hard-m7-fableswarm2.md#f152-st05-stg_hit_spin_step-980-b-worker-w5-stays-functional), [tail-census](tail-census.md) |
| F161 | `st07/attract_demo` | `Stg_entry_setup` | 348 | RECT | 9 differing lines (census) | The byte-identical form reads word 7 of the seven-word `D_80105658` (bound overrun, never FAKEMATCH); explicit area-7 handling measured 35 / 28 lines at 368 B. | done: PS1EXACT(P5 bound-overrun/M5 F354/M27/M15) body at `f08ca59fd1` (lane commit `8256109004`) | [framesib2](hard-m7-framesib2.md#m7-framesib2-r1-lane6-frame-sibling-and-carry-temp-rows-allowed-devices-edited-bodies), [retry34d](hard-m7-retry34d.md#measured-tries) |
| F165 | `st09/ground_attacker` | `St09_init_ground_offset_actor` | 356 | COPY | 6 differing lines (census) | Word aliases restore the clear schedule; the negative slot comes only from signed PS1 address arithmetic, which establishes no containing allocation or field owner [P5/M34] (no ruling); caching the slot leaves 6 lines. Added after the closerows1 review (P3, orchestrator 2026-12-17 02:0x). | done: PS1EXACT(P5/M34) at `76ddc9f1e1` (lane commit `56fe6f5be9`) | [fnlstage7](hard-m7-fnlstage7.md#private-matches-and-carried-rulings), [stgpromo5](hard-m7-stgpromo5.md#dispositions), [tail-census](tail-census.md) |
| F174 | `st09/tile_triggers_and_shootables` | `Stg_spawn_pass_class21` | 924 | EXT | 179 differing lines (census) | The 0-line form lets a signed kind byte index before the two-object turn table [M6]/[P5]; refused, original body restored. | done: PS1EXACT(M6/P5) at `b742601b84` (lane commit `6c258da9c9`) | [ovlpromo5](hard-m7-ovlpromo5.md#dispositions) |
| F177 | `st0a/woods_boss` | `Stg_woods_boss_step_circle` | 1092 | COPY | 4 differing lines (census) | `u32-all-calls` 0/0 at 1092 B: the fourth coordinate passed as an ignored word argument (a private view with no shared layout contract, [P5]). closerows1 recorded it as "final: no untried lever". | done: PS1EXACT(P5/M15) at `f43d113ad1` (lane commit `0e6c037c57`) | [fnlstage7](hard-m7-fnlstage7.md#stage-functional-pass-7), [closerows1](hard-m7-closerows1.md) |
| F182 | `st0b/effects_and_shots` | `Stg_aim_state_start` | 372 | RED | 22 differing lines (census) | Byte-identical only with the duplicate position saves (`rowtab-two-position-words`, [M37 R2]); closerows3 fix round: no untried lever. | done: PS1EXACT(M37 R2) at `72a271cc76` (lane commit `d00835993c`) | [closerows3](hard-m7-closerows3.md#hard-m7-closerows3-one-hand-round-on-five-close-census-rows-tailplan-q1) |
| F189 | `st0d/boat_shop_scenes` | `Stg_aim_state_start` | 372 | RED | 22 differing lines (census) | As F182. | done: PS1EXACT(M37 R2) at `72a271cc76` (lane commit `d00835993c`) | [closerows3](hard-m7-closerows3.md#hard-m7-closerows3-one-hand-round-on-five-close-census-rows-tailplan-q1) |
| F194 | `st0e/switches_and_objects` | `Stg_fx_sparks_update` | 864 | ARG | 103 differing lines (census) | One round (sparkabi1): two-byte endpoint alignment recovered the eight halfword loads but added stores and broke the MATCHING line helper; no untried lever. | **final** | [sparkabi1](hard-m7-sparkabi1.md) |
| F208 | `st14/stage_objects` | `Stg_fx_sparks_update` | 864 | ARG | 103 differing lines (census) | As F194 (sparkabi1). | **final** | [sparkabi1](hard-m7-sparkabi1.md) |
| F210 | `st14/boss_and_lake_group` | `St14_step_walk_and_turn` | 1076 | CALL | 4 differing lines (census) | An int-returning private alias of `func_8002FEA4` differs only in the `jal` symbol names; the callee returns nothing (f210ret1), so [M11]/[P5] refuse it (W4 ruling, user 2026-12-05). closerows1 recorded it as "final: no untried lever". | done: PS1EXACT(M11/P5) at `a38d5dc288` (lane commit `03767ef0da`) | [opusswarm2](hard-m7-opusswarm2.md#f210-st14-st14_step_walk_and_turn-1076-b-worker-w4), [f210ret1](hard-m7-f210ret1.md#result) |
| F213 | `st17/orbit_actor` | `St17_cursor_effect_start` | 280 | CALL | 2 differing lines (census) | Byte-identical only with a five-argument call of a callee that reads six (outside [M43]). | done: PS1EXACT(M7/P5) at `aec2188abf` (lane commit `98026dfd0c`) | [closerows2](hard-m7-closerows2.md), [fablepass13](hard-m7-fablepass13.md#f213-st17_cursor_effect_start) |
| F215 | `st17/point_actors_shots` | `St17_draw_sphere_quads` | 496 | SET | 62 lines, -24 B; best hand form 25 lines (sphquads1; sphquads2 26 and 63); perm-hard 2: best 1713 (6 of 6 seeds done; seeds 2078 / 1923 / 1970 / 1713 / 1718 / 1888) | The colour fold, radius and spill placement drift together; moving the combine either side of allocation did not beat 25 lines; no close form, so no TAILPLAN hand round. | **final** (sweep done; the one trial a log names, sphquads1's separate command-plus-middle-byte temporary, is the trial sphquads2 ran: 26 and 63 lines) | [sphquads2](hard-m7-sphquads2.md), [sphquads1](hard-m7-sphquads1.md#seeded-searches), [opusswarm2](hard-m7-opusswarm2.md#f215-st17-st17_draw_sphere_quads-496-b-worker-w4) |
| F217 | `st19/near_actors_and_gun_foes` | `St19_step_aim_release_child` | 912 | REG | 140 differing lines (census); perm-hard 2: best 3803 (6 of 6 seeds done; seeds 3803 / 3803 / 3813 / 3803 / 3803 / 3803) | One hand round (hardhand8, 609 trials, best 50 lines at size); perm-hard 2 seeds 1 to 6 done, best 3803. | **final** | [hardhand8](hard-m7-hardhand8.md) |
| F227 | `st1a/boss_and_shots` | `Stg_step_scaled_motion` | 704 | FRAME | linked `tools/diff.py` MATCH (m7-halfpair227, 2026-12-17) | It does not stay: **MATCHING** since m7-halfpair227. The lead hardhand5 named was tried: the integer parts of the fixed position read as halfword pairs (`StgRecPosHalves`) with pos.y stored twice give the whole position block; the 0x40 frame comes from each clamp arm's own s16 bound with s32 compare values, not from a 16-byte stack object. | **done: MATCHING** (no longer one of the FUNCTIONAL rows; kept here for the record) | [halfpair227](hard-m7-halfpair227.md), [hardhand5 lead](hard-m7-hardhand5.md#left), [astramax2](hard-m7-astramax2.md#f227--stg_step_scaled_motion) |
| F229 | `st1a/boss_and_shots` | `Stg_colour_fade_step` | 436 | CALL | 8 differing lines (census) | Byte-identical only with a `void` callee declared to return a value ([M11]/[P5]). | done: PS1EXACT(M11/P5) at `e6b8ac5d33` (lane commit `03b8234955`) | [closerows2](hard-m7-closerows2.md) |
| F230 | `st1a/boss_and_shots` | `Stg_colour_fade_step_alt` | 436 | CALL | 8 differing lines (census) | As F229 (identical asm). | done: PS1EXACT(M11/P5) at `e6b8ac5d33` (lane commit `03b8234955`) | [closerows2](hard-m7-closerows2.md) |
| F232 | `st1a/effects` | `Stg_fx_sparks_update` | 864 | ARG | 103 differing lines (census) | As F194 (sparkabi1). | **final** | [sparkabi1](hard-m7-sparkabi1.md) |
| F234 | `st1a/effects` | `Stg_place_owner_orbit_sprite` | 536 | ADDR | 59 differing lines (census); perm-hard 2: best 2478 (6 of 6 seeds done; seeds 2668 / 2478 / 2641 / 2680 / 2688 / 2688) | The `SceneIdView` `u16` member over two scene bytes ([M34], OF8-Q1 (c)): 12 lines, names only; one hand round (handround3) best legal 16 lines at size; perm-hard 2 done. | done: PS1EXACT(M34 scene view) at `ec1767c06b` (lane commit `a23d553755`) | [opusform8](hard-m7-opusform8.md#the-exact-form-not-committed-it-needs-the-view-m34-refuses), [handround3](hard-m7-handround3.md) |
| F241 | `st1d/key_door` | `Stg_spawn_pass_nodes` | 1248 | SCHED | 5 real lines, 1,252 / 1,248 B; one hand round (handround1): 31 to 103 lines, none better; 18 exit-shape forms (exitshape241): none byte-identical, the body's own shape still best (1,252 B, score 300); perm-hard 2: best 300 (6 of 6 seeds done; seeds 300 / 300 / 300 / 300 / 300 / 300) | reorg cannot move the group-one `i = 1` into the head compare's delay slot (s3 is live on the fall-through). | **final**: the one named lever ([handround1](hard-m7-handround1.md#f241-stg_spawn_pass_nodes-st1d), a different shape of group 0's exit) was tried by m7-exitshape241: 18 forms of group 0's and group 1's exit, none byte-identical; only peeling group 0's loop fills the slot, at +200 B, so s3 stays live across the loop's back edge whatever the exit's spelling. Reopens only on new evidence about the object, the call or the exact access, or a user ruling (the stopping rule) | [exitshape241](hard-m7-exitshape241.md), [handround1](hard-m7-handround1.md#f241-stg_spawn_pass_nodes-st1d), [handround1 lever](hard-m7-handround1.md#f241-stg_spawn_pass_nodes-st1d), [hardhand4](hard-m7-hardhand4.md#st1d-stg_spawn_pass_nodes-srcovlst1dkey_doorc-1248-b) |
| F247 | `support/support_screen` | `Support_draw_weapon_list` | 2920 | FRAME | 580 differing lines (census) | FINAL NOW (TAILPLAN-Q2 adj. 1): 580 lines, -52 B, 0x98 vs 0x40 frame; the best form uses refused constructs, [M34] still applies. | **final** | [opusswarm2](hard-m7-opusswarm2.md#f247-support-support_draw_weapon_list-2920-b-worker-w8) |

## What was open at the close of TAILPLAN

No row has a lever that a cited log names and nobody has tried (0 rows, 0 bytes). The four rows the fix round m7-tailreport1fix1
listed here are closed:

- **F241 `Stg_spawn_pass_nodes`** (1,248 B, 5 lines, +4 B): closed, final. m7-exitshape241 tried the lever
  ([handround1](hard-m7-handround1.md#f241-stg_spawn_pass_nodes-st1d), a different shape of group 0's exit): 18 forms of group 0's and group 1's exit, none
  byte-identical; only peeling group 0's loop fills the head compare's delay slot, at +200 B
  ([exitshape241](hard-m7-exitshape241.md)).
- **F109 `Model_block_draw`** (984 B): closed, final. m7-colourlife109 tried the lever
  ([modelblkshape1](hard-m7-modelblkshape1.md#colour-transfer-slots-and-searches), the colour lifetime under a packet that overlaps the scratch colour word): the
  colour is sampled once per list (the PC body was fixed), and none of its 36 forms is byte-identical
  ([colourlife109](hard-m7-colourlife109.md)). Sweep seed 6 is done: score 31423 (search job `261217-175555-e82c3c`, the third
  launch), so all 6 seeds are done with no hit, best 28477.
- **F227 `Stg_step_scaled_motion`** (704 B): closed. m7-halfpair227 tried the lead hardhand5 left (the fixed position typed as
  halfword pairs, read off the double pos.y store) and the function is MATCHING ([halfpair227](hard-m7-halfpair227.md)).
- **F032 `Backdrop_draw_layers`** (1,320 B): closed, final. Its one named lever ([bdlayers1](hard-m7-bdlayers1.md#where-it-stands)) cannot
  remove the last 38 lines by the same log's account, and the measured exact form needs the `absolute_externs` route the user
  refused twice (F032-Q1 (b)). It reopens only on a user ruling that admits new absolute externs.
- **The 29 rows with a refused exact form** (candidates at the closing report): each has a known exact form that a rule refuses for MATCHING and FAKEMATCH. ZERODIFF-Q1 (b) was answered (a) for all 29 on
  2026-12-17: m7-ps1exact6 (9 rows), m7-ps1exact7 (9 rows) and m7-ps1exact8 (11 rows) landed them as PS1-exact ([P21]);
  m7-tailclose1 records the end state.
- **The 22 final rows** reopen only on new evidence about the object, the call or the exact access, or a user ruling (the
  stopping rule, [`docs/hard.md`](../hard.md)).

### The re-check of the final rows (m7-tailreport1fix1)

Each of the 21 rows the first report marked final, and F109, read against every log its row cites (the table is that fix
round's record; the F241 and F109 levers it found open were tried afterwards, as its last two rows now say). "Needs a ruling" is not an
untried lever: the route is refused or unruled, so no round may try it.

| Rows | Cited logs read | Named lever that nobody tried? |
|---|---|---|
| F017, F018 | ringlife1, clsring1 | No. ringlife1 ends both on the census stop rule (the next step would duplicate a counter load; no placement reaches the size); clsring1: the device-free forms are exhausted at the exact size. |
| F020 | hardhand7, handround2 | No. handround2: no width or placement improved on the 3 lines; nothing carried. |
| F021 | handround3, hardhand2 | No. handround3's "Left" states what a match needs (a second address giv) and that none of its 14 spellings, hardhand2's 340 comparisons or the seeds gave it; it names no form to try. |
| F022, F023, F024 | cdcall1 | No. The only route named needs a ruling that lifts F032-Q1 (b) (`absolute_externs`, refused). |
| F062 | handround1, stgfxshape1, opusswarm2 | No. The scalar spelling is a PS1-exact question (an absolute extern or the refused second alias) and would still leave the halving tie; handround1 found no hand form for the tie; the seeds opusswarm2 carried wait on rulings. |
| F075, F118, F247 | partcoll1, opusswarm2 | Final by the user's ruling (TAILPLAN-Q2 adj. 1, "final now"), whatever the logs carry: partcoll1 does name a next step (the `-da` dump), opusswarm2 carries a question for F247. |
| F094 | handround2, fbmain2 | No. handround2 keeps the original lookup; fbmain2's L2 shape needs the user's ruling (out of scope there), and its untried L1 index belongs to F091, not this row. |
| F134 | handround1, hardhand6 | No. handround1 carries "no lever left by hand". |
| F139 | handround2, fbxarg1 | No. The closing form needs a `scalar-extern` ([P5], refused) and a further ruling. |
| F194, F208, F232 | sparkabi1 | No. The experiment ended; the by-value type is kept. |
| F215 | sphquads2, sphquads1, opusswarm2 | No. sphquads1's future trial (a separate temporary for the command and middle byte) is what sphquads2 ran. opusswarm2 carries a condition for any lever, not a lever. |
| F217 | hardhand8 | No. "A further retry would need a way to address both differences": none is named; the permuter run opusswarm2 carried was made. |
| **F227** | hardhand5, astramax2, halfpair227 | The lever hardhand5's "Left" named (the halfword-pair typing of the fixed position) was tried by m7-halfpair227 and matched: MATCHING. |
| **F241** | handround1, hardhand4 | **Yes** at the fix round: the group-0 exit shape. Tried since by m7-exitshape241 (18 forms, no match): final. |
| **F109** | modelblkshape1 | **Yes** at the fix round: the colour-lifetime probe. Tried since by m7-colourlife109 (36 forms, no match): final. |

## Functest audit (m7-finalaudit1, FINALAUDIT-Q1 (a))

A final row is final because its functest stands in for byte identity, so each test must reach the condition its row names.
Method: `tools/pc/functest_cov.py --final` (MJS `261218-053451-2f4950`, rev `d4ef24199f`) compiles each row's source again at
`-O0 --coverage`, runs only that row's functest and reads gcov's line and branch counts; the conditions were read in each
test's cases. "Branches" counts the arms taken at least once. All 22 tests PASS; every line and every branch arm of each
final function runs.

| Row | Function | Functest | Lines | Branches | Condition the row names | Reached | How shown |
|---|---|---|---|---|---|---|---|
| F017 | `Load_screen_spin_step` | `Load_screen_spin_step` | 38/38 | 8/8 | db placement (codegen only) | yes | coverage: every path |
| F018 | `Load_screen_close_ring` | `Load_screen_close_ring` | 70/70 | 18/18 | as F017 | yes | coverage |
| F020 | `Sound_init` | `Sound_init` | 36/36 | 4/4 | register allocation only | yes | coverage |
| F021 | `Sound_mixer_step` | `Sound_mixer_step` | 63/63 | 35/35 | the address giv (codegen only) | yes | coverage |
| F022 | `Cd_read_buffer_start` | `Cd_read_buffer_start` | 15/15 | 0/0 | `&Cd_result` passed to each call | yes | coverage |
| F023 | `Cd_state_read_range` | `Cd_state_read_range` | 52/52 | 22/22 | as F022 | yes | coverage |
| F024 | `Cd_state_read_chunks` | `Cd_state_read_chunks` | 261/261 | 104/104 | as F022 | yes (after a fixture) | the false arm of the sound bank close (slot `v == -1`, line 2733) did not run; the closed-slot fixture (`d4ef24199f`, one scene in four) drives it; its extra draws let the generator's `0x100 + rnd(0x300)` give a type 1 an odd column below 0x140, which the model word-copies (a PS1 address error, outside the game's inputs; `make pc-san-test` misaligned store, gate `261218-055210-de6720`): `8432a9175c` keeps those columns even |
| F032 | `Backdrop_draw_layers` | `Backdrop_draw_layers` | 70/70 | 22/22 | shared `[]` base addresses (codegen only) | yes | coverage |
| F062 | `StgFx_step_effect` | `StgFx_step_effect` | 41/41 | 17/17 | the `D_800B5338` update and the halving | yes | coverage |
| F075 | `Map_part_collide` | `Map_part_collide` | 164/164 | 105/105 | final by ruling (size) | yes | coverage |
| F094 | `Hud_draw_weapon_gauge` | `Hud_draw_weapon_gauge` | 28/28 | 8/8 | the 0x7fff entry and the table lookup | yes | coverage; cases with entry 0x7FFF (the unlimited sprite) and table index -2 |
| F109 | `Model_block_draw` | `Model_block_draw` | 95/95 | 12/12 | a packet overlapping the scratch colour word | yes | coverage; the three `overlap()` cases (two triangles, quad after triangle, two quads) |
| F118 | `Nearobj_pair_collide` | `Nearobj_pair_collide` | 99/99 | 32/32 | the endpoint carried from the prior call | yes | coverage; the `seqs` rows run on one stack and count `kwrite` (endpoint written) and `kread` (a carried nonzero endpoint read), each asserted above 150 |
| F134 | `Stg_scene_phase_step` | `st02_Stg_scene_phase_step` | 31/31 | 4/4 | accum load placement (codegen only) | yes | coverage |
| F139 | `St03_step_area_2_scene_select` | `st03_St03_step_area_2_scene_select` | 74/74 | 39/39 | word save and restore | yes | coverage |
| F194 | `Stg_fx_sparks_update` (st0e) | `st14_Stg_fx_sparks_update` | 33/33 | 12/12 | halfword endpoint loads (signed values) | yes | coverage; radii include -32768, -1, 0, 32767 |
| F208 | `Stg_fx_sparks_update` (st14) | `st14_Stg_fx_sparks_update` | 33/33 | 12/12 | as F194 | yes | as F194 |
| F232 | `Stg_fx_sparks_update` (st1a) | `st14_Stg_fx_sparks_update` | 33/33 | 12/12 | as F194 | yes | as F194 (the earlier 0-call reading was a tool fault, fixed in `d70d6a2799`) |
| F215 | `St17_draw_sphere_quads` | `st17_St17_draw_sphere_quads` | 32/32 | 4/4 | colour fold and radius (codegen only) | yes | coverage |
| F217 | `St19_step_aim_release_child` | `st19_St19_step_aim_release_child` | 70/70 | 28/28 | register allocation only | yes | coverage |
| F241 | `Stg_spawn_pass_nodes` | `st1d_Stg_spawn_pass_nodes` | 85/85 | 42/42 | group exits (codegen only) | yes | coverage |
| F247 | `Support_draw_weapon_list` | `support_Support_draw_weapon_list` | 250/250 | 48/48 | final by ruling (frame) | yes | coverage |

**PS1-exact functions.** 55 `PS1EXACT` markers: 35 two-arm functions (FUNCTIONAL C under `NON_MATCHING`, the exact C in
`#else`) and about 20 single-body functions (TAIL-Q1b: the same text in both builds). The same coverage run built each two-arm
function's PC arm and ran its functest: all 35 PASS with every line run, except `Nearobj_pick_screen_centre` (56/63 lines,
45/62 branch arms; line 294 cannot run because the loop runs once; 279, 309-312 and 354 are carried below). Each marker's rule
names agree with the census row, except F001 `Logo_fade_setup`: the marker says M27, the census row says M27/M34 (a document
mismatch, carried).
