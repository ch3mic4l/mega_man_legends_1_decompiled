# Hard functions

Functions that did not match inside the time box (45 min manual + 30 min permuter, `CLAUDE.md`). Each entry says
where it stands and what is still off, so a later attempt does not start from zero. They stay `INCLUDE_ASM`.

This file is kept under the 512 KB cap of `tools/check_hygiene.py`: later and longer sections live in `docs/hard-*.md`
(`docs/hard-ptrorder.md`, `docs/hard/hard-m7-*.md`); `tools/next.py` reads the `###` headings of all of them.

The four large main render/effect entries converted by m7-mainbig3 are now
FUNCTIONAL with independent equivalence tests; figures and remaining gaps:
[`hard/hard-m7-mainbig3.md`](hard/hard-m7-mainbig3.md).

## Final (TAILPLAN-Q1/Q2)

User rulings TAILPLAN-Q1 (2026-12-16 22:01, the stopping rule) and TAILPLAN-Q2 (a) with adjustment 1 (2026-12-17 00:43): a
[tail-census](hard/tail-census.md) row with no lever left that nobody has tried is **final**. It stays FUNCTIONAL (INCLUDE_ASM on
the PS1, its tested C on the PC, functest kept), is finished, and is no longer worked: no further rounds, sweeps or retries unless
new evidence about the object, the call or the exact access appears, or the user rules otherwise. Recorded by m7-tailfinal1;
the rounds that reported since (closerows1/2/3, sparkabi1, ringlife1, cdcall1, handround1/2/3, hardhand8, ps1exact2 to 5,
hasmtier2) were folded in by m7-taildocs1 (2026-12-17), which also gives every census row its
[current disposition](hard/tail-census.md#current-disposition-of-the-79-rows-m7-taildocs1-2026-12-17).

**The tail is finished (m7-tailclose1, 2026-12-18): [hard/tail-final.md](hard/tail-final.md)** holds the project's totals measured
by `tools/progress.py` and the 52 functions that were FUNCTIONAL at the closing report (m7-tailreport1, 2026-12-17), each by name
with its end state. Since that report: F227 `Stg_step_scaled_motion` is MATCHING (m7-halfpair227,
[hard/hard-m7-halfpair227.md](hard/hard-m7-halfpair227.md)); the levers named for F241 and F109 were tried without a match
(m7-exitshape241, m7-colourlife109) and F032 was closed (m7-tailfinal2), so all three are final; the user answered ZERODIFF-Q1 (b)
with (a) for all 29 exact-form rows (2026-12-17) and m7-ps1exact6, m7-ps1exact7 and m7-ps1exact8 landed every one as PS1-exact
(none stopped; F116 matched without the `absolute_externs` route); the permuter sweep perm-hard 2 is complete (90 of 90 seeds done,
0 hits). **22 functions stay FUNCTIONAL (32,292 B), all final**; nothing is a candidate and nothing is open. F032 and (by its
first logged form) F116 are the two rows with a known byte-exact form behind `absolute_externs`, the one route the user
excluded: F116 found another form and is done, F032 did not and is final.

**End state of the 79 census rows (m7-tailclose1; counted from the rows of [hard/tail-final.md](hard/tail-final.md) and of the
[census disposition table](hard/tail-census.md#current-disposition-of-the-79-rows-m7-taildocs1-2026-12-17)):**

| Disposition | Rows |
| --- | ---: |
| MATCHING (F035, F036, m7-walkmask1; F227, m7-halfpair227) | 3 |
| FAKEMATCH (F216, m7-handround2; F238, m7-reapply238 + reapply238b, narrow-latch; F218, m7-pointrow1, narrow-latch) | 3 |
| PS1-exact, landed ([P21]): 20 by m7-ps1exact2 to m7-ps1exact5, 29 by m7-ps1exact6/7/8 (the second table below) | 49 |
| Hand-written assembly tier (F004, F005; 11 functions in the tier with the nine block functions) | 2 |
| FUNCTIONAL, final (the table below without F004 and F005) | 22 |
| **Total** | **79** |

The 22 final rows (32,292 B) by the way they closed:

| How the row closed | Rows |
| --- | ---: |
| final by the user's ruling (TAILPLAN-Q2 adj. 1): F075, F118, F247 | 3 |
| one round or hand round, no match, no untried lever: F017, F018, F020, F021, F139, F194, F208, F217, F232 | 9 |
| only the refused `absolute_externs` route is left: F022, F023, F024 (cdcall1), F032 (measured exact form, m7-tailfinal2) | 4 |
| the lever its log named was tried, no match: F109 (m7-colourlife109), F241 (m7-exitshape241) | 2 |
| permuter sweep over with no hit and no lever left: F062, F094, F134, F215 | 4 |
| **Total** | **22** |

Every final row reopens only on the condition in its "Reopens only on" cell: the stopping rule's (new evidence about the object,
the call or the exact access, or a user ruling), narrowed for the `absolute_externs` rows to a user ruling that admits new
absolute externs. F004 and F005 are in the table for the record of TAILPLAN-Q2c; they are not FUNCTIONAL rows.

| ID | Function | Unit | Class | Why final | Reopens only on | Cites |
| --- | --- | --- | --- | --- | --- | --- |
| F075 | `Map_part_collide` | main/collide_moji_hud | FRAME | FINAL NOW (TAILPLAN-Q2 adj. 1): far off (1,707 lines, -468 B) and very large; the 654-line form depends on dead work and still misses size. | a user ruling (final by TAILPLAN-Q2 adj. 1), or new evidence as above | [partcoll1](hard/hard-m7-partcoll1.md#permuter-m7-partcoll1fix1) |
| F247 | `Support_draw_weapon_list` | support/support_screen | FRAME | FINAL NOW (TAILPLAN-Q2 adj. 1): 580 lines, -52 B, 0x98 vs 0x40 frame; the best form uses refused constructs, [M34] still applies. | a user ruling (final by TAILPLAN-Q2 adj. 1), or new evidence as above | [opusswarm2](hard/hard-m7-opusswarm2.md#f247-support-support_draw_weapon_list-2920-b-worker-w8) |
| F118 | `Nearobj_pair_collide` | main/nearobj_collide | ABI | FINAL NOW (TAILPLAN-Q2 adj. 1): 363 lines, +300 B; the endpoint persists from the prior call and a zeroed residue breaks PC behaviour. | a user ruling (final by TAILPLAN-Q2 adj. 1), or new evidence as above | [opusswarm2](hard/hard-m7-opusswarm2.md#f118-main-nearobj_pair_collide-2060-b-worker-w2) |
| F004 | `Stack_switch_scratchpad` | main/game_states | SP | HAND-WRITTEN TIER (TAILPLAN-Q2c, m7-hasmtier2): saves `$sp` and loads the scratchpad stack top, which no C compiler writes from a constant; INCLUDE_ASM on the PS1, the empty PC C and its functest kept (`tools/handasm.py`). | not a FUNCTIONAL row: hand-written tier, the PS1 bytes are the original assembly | [tail-census](hard/tail-census.md#architectural-stack-pointer-sp) |
| F005 | `Stack_restore_scratchpad` | main/game_states | SP | HAND-WRITTEN TIER (TAILPLAN-Q2c, m7-hasmtier2): reloads `$sp` from the saved word, as F004. | as F004 | [tail-census](hard/tail-census.md#architectural-stack-pointer-sp) |
| F017 | `Load_screen_spin_step` | main/cd_loader | REG | One round (ringlife1): the spin step's db placement found no size match; no untried lever. | new evidence about the object, the call or the exact access, or a user ruling | [ringlife1](hard/hard-m7-ringlife1.md) |
| F018 | `Load_screen_close_ring` | main/cd_loader | REG | One round (clsring1 + ringlife1): the better FUNCTIONAL body (70 -> 34 differing lines at the exact 1,624 B) landed; no match, no untried lever. | new evidence about the object, the call or the exact access, or a user ruling | [ringlife1](hard/hard-m7-ringlife1.md), [clsring1](hard/hard-m7-clsring1.md) |
| F020 | `Sound_init` | main/cd_loader | SET | Three linked lines left at size (hardhand7); one hand round (handround2, 29 new forms) no match; perm-hard 2 seeds 1 to 6 done, best 130. | new evidence about the object, the call or the exact access, or a user ruling | [hardhand7](hard/hard-m7-hardhand7.md#disposition), `hard-m7-handround2.md` (lane7, tip t1188) |
| F021 | `Sound_mixer_step` | main/cd_loader | REG | One hand round (handround3) no legal match (best 23 lines at size); the 11-line form needs an overlapping column [M1]; perm-hard 2 seeds 1 to 6 done, best 110. | new evidence about the object, the call or the exact access, or a user ruling | [handround3](hard/hard-m7-handround3.md), [hardhand2](hard/hard-m7-hardhand2.md#sound_mixer_step) |
| F022 | `Cd_read_buffer_start` | main/cd_loader | ADDR | One round (cdcall1, census lever 4): no match; the per-call rebuild of `&Cd_result` is reachable only through the refused `absolute_externs` route (F032-Q1 (b)). | a user ruling that admits new absolute externs | [cdcall1](hard/hard-m7-cdcall1.md) |
| F023 | `Cd_state_read_range` | main/cd_loader | ADDR | As F022 (cdcall1). | a user ruling that admits new absolute externs | [cdcall1](hard/hard-m7-cdcall1.md) |
| F024 | `Cd_state_read_chunks` | main/cd_loader | ADDR | As F022 (cdcall1). | a user ruling that admits new absolute externs | [cdcall1](hard/hard-m7-cdcall1.md) |
| F139 | `St03_step_area_2_scene_select` | st03/area_spawns_and_forest_scenes | ADDR | One hand round (handround2, 22 new forms) no match, the word save and restore kept; perm-hard 2 seeds 1 to 6 done, best 329. | new evidence about the object, the call or the exact access, or a user ruling | `hard-m7-handround2.md` (lane7, tip t1188), [fbxarg1](hard/hard-m7-fbxarg1.md#finding-l2-does-not-reproduce-asm-fact-2) |
| F194 | `Stg_fx_sparks_update` | st0e/switches_and_objects | ARG | One round (sparkabi1): two-byte endpoint alignment recovered the eight halfword loads but added stores and broke the MATCHING line helper; no untried lever. | new evidence about the object, the call or the exact access, or a user ruling | [sparkabi1](hard/hard-m7-sparkabi1.md) |
| F208 | `Stg_fx_sparks_update` | st14/stage_objects | ARG | As F194 (sparkabi1). | new evidence about the object, the call or the exact access, or a user ruling | [sparkabi1](hard/hard-m7-sparkabi1.md) |
| F232 | `Stg_fx_sparks_update` | st1a/effects | ARG | As F194 (sparkabi1). | new evidence about the object, the call or the exact access, or a user ruling | [sparkabi1](hard/hard-m7-sparkabi1.md) |
| F217 | `St19_step_aim_release_child` | st19/near_actors_and_gun_foes | REG | One hand round (hardhand8, 609 trials, best 50 lines at size); perm-hard 2 seeds 1 to 6 done, best 3803. | new evidence about the object, the call or the exact access, or a user ruling | [hardhand8](hard/hard-m7-hardhand8.md) |
| F032 | `Backdrop_draw_layers` | main/world_draw | ADDR | The measured byte-exact form (174 -> 0) needs three more `absolute_externs`, refused twice by the user (F032-Q1 (b), 2026-12-07; TAILPLAN-Q1's NOT list, 2026-12-16); its body text was not kept. Perm-hard 2 came back far (best 3792, best plain form 163 lines), so no hand attempt (TAILPLAN-Q1); the one lever bdlayers1 names cannot remove the last 38 lines. Reopens only on a user ruling that admits new absolute externs (m7-tailfinal2). | a user ruling that admits new absolute externs | [fableswarm2](hard/hard-m7-fableswarm2.md#f032-main-backdrop_draw_layers-1320-b-worker-w2-stays-functional), [bdlayers1](hard/hard-m7-bdlayers1.md#where-it-stands) |
| F109 | `Model_block_draw` | main/actor_math | SCHED | The named lever (the colour lifetime under an overlapping packet) was tried by m7-colourlife109: the colour is sampled once per list (PC body fixed: 215 lines at 992 B against 984 B); 36 forms, none byte-identical; perm-hard 2 seeds 1 to 6 done, best 28477. No untried lever (m7-tailfinal2). | new evidence about the object, the call or the exact access, or a user ruling | [colourlife109](hard/hard-m7-colourlife109.md), [modelblkshape1](hard/hard-m7-modelblkshape1.md#colour-transfer-slots-and-searches) |
| F241 | `Stg_spawn_pass_nodes` | st1d/key_door | SCHED | The named lever (the shape of group 0's exit) was tried by m7-exitshape241: 18 forms, none byte-identical (5 lines, +4 B left); only peeling group 0's loop fills the delay slot, at +200 B; one hand round (handround1) and perm-hard 2 (6 seeds, best 300) before it. No untried lever (m7-tailfinal2). | new evidence about the object, the call or the exact access, or a user ruling | [exitshape241](hard/hard-m7-exitshape241.md), [handround1](hard/hard-m7-handround1.md) |
| F062 | `StgFx_step_effect` | main/stage_fx | ADDR | The first `D_800B5338` update is by symbol in the target: cc1 emits that only for a scalar declaration of a word this file declares as a record (an absolute extern or the refused second alias); the halving register is a local-alloc tie the searches did not move. Best evidence: 7 lines at 592 / 592 B; one hand round (handround1): no new legal form; perm-hard 2: best none better than the start (6 of 6 seeds done; seeds none / none / none / none / none / none). | new evidence about the object, the call or the exact access, or a user ruling | [handround1](hard/hard-m7-handround1.md#f062-stgfx_step_effect-main), [stgfxshape1](hard/hard-m7-stgfxshape1.md#result), [opusswarm2](hard/hard-m7-opusswarm2.md#f062-main-stgfx_step_effect-592-b-worker-w5) |
| F094 | `Hud_draw_weapon_gauge` | main/collide_moji_hud | ADDR | `Weapon_slot_stat_tables` is folded into the low half and 0x7fff comes late; the real loop hoists too much; `volatile` is not allowed (TAILPLAN-Q1). Best evidence: 38 lines, -4 B; one hand round (handround2, 18 new forms): no match; perm-hard 2: best 412 (6 of 6 seeds done; seeds 717 / 412 / 713 / 713 / 713 / 713). | new evidence about the object, the call or the exact access, or a user ruling | [handround2](hard/hard-m7-handround2.md#f094--maincollide_moji_hud--hud_draw_weapon_gauge), [fbmain2](hard/hard-m7-fbmain2.md#f094-hud_draw_weapon_gauge-520-b-frame-0x38) |
| F134 | `Stg_scene_phase_step` | st02/opening_flight_scene | SET | sched places the accum load after the first display store whatever the source order; the uninitialized pointer seed that moves it fails [P5]. Best evidence: 10 lines at 360 / 360 B; one hand round (handround1, 16 forms): best ties at 10 lines; perm-hard 2: best 300 (6 of 6 seeds done; seeds 300 / 370 / 370 / 370 / 370 / 300). | new evidence about the object, the call or the exact access, or a user ruling | [handround1](hard/hard-m7-handround1.md#f134-stg_scene_phase_step-st02), [hardhand6](hard/hard-m7-hardhand6.md#stg_scene_phase_step) |
| F215 | `St17_draw_sphere_quads` | st17/point_actors_shots | SET | The colour fold, radius and spill placement drift together; moving the combine either side of allocation did not beat 25 lines; no close form, so no TAILPLAN hand round. Best evidence: 62 lines, -24 B; best hand form 25 lines (sphquads1; sphquads2 26 and 63); perm-hard 2: best 1713 (6 of 6 seeds done; seeds 2078 / 1923 / 1970 / 1713 / 1718 / 1888). | new evidence about the object, the call or the exact access, or a user ruling | [sphquads2](hard/hard-m7-sphquads2.md), [sphquads1](hard/hard-m7-sphquads1.md#seeded-searches), [opusswarm2](hard/hard-m7-opusswarm2.md#f215-st17-st17_draw_sphere_quads-496-b-worker-w4) |

### Exact form existed (refused as MATCHING / FAKEMATCH): the 29 ZERODIFF-Q1 (b) rows, all done as PS1-exact

Orchestrator addition to m7-tailfinal1 (2026-12-17 01:1x): a row whose hard logs show a byte-identical form that the rules
refuse was not final and had no untried lever either; it was a candidate for the PS1-exact route (the refused exact C kept in
the PS1 arm, `PS1EXACT(rule)`, [P21]). ZERODIFF-Q1 (b) was answered (a) for all 29 rows by the user on 2026-12-17, and
m7-ps1exact6 (9 rows, 6,212 B), m7-ps1exact7 (9 rows, 3,784 B) and m7-ps1exact8 (11 rows, 6,228 B) landed them: 29 rows,
16,224 B, none stopped. The refusal of each form as MATCHING or FAKEMATCH stands; the tier is byte-identical on the PS1 only and
keeps the PC C and its functest. The fifth column names the refused construct and the rule that refuses it, the sixth the marker
and the commit on mml1-1.0 (the lane's own commit in brackets), as in [hard/tail-final.md](hard/tail-final.md).
F218 `St19_step_point_fx_then_flag` left this table on 2026-12-17: FAKEMATCH(narrow-latch) by m7-pointrow1
([log](hard/hard-m7-pointrow1.md)), without the refused byte view.

| ID | Function | Unit | Class | Exact form and why it was refused as MATCHING / FAKEMATCH | Done as | Cites |
| --- | --- | --- | --- | --- | --- | --- |
| F097 | `Start_strip_digits_draw` | main/start_menu | RED | The only matching form (S14) recomputes the loop count, closed by LOOP-Q1 (c) [M16]; no form without it reaches the target's five movables; 21 forms + catPrimLen measured. | **done, PS1-exact**: PS1EXACT(M16) `1f30ff9087` (lane commit `4f1426c062`) | [loopthresh1](hard/hard-m7-loopthresh1.md#why-loopcs-movable-threshold-measured), [fnlmain8](hard/hard-m7-fnlmain8.md#main-functional-pass-8-m7-fnlmain8-second-attempt-after-fnlmain7) |
| F098 | `Start_pair_digits_draw` | main/start_menu | RED | As F097 (P14 needs the same refused recompute); 22 forms + 10 measured variants. | **done, PS1-exact**: PS1EXACT(M16) `1f30ff9087` (lane commit `4f1426c062`) | [loopthresh1](hard/hard-m7-loopthresh1.md#why-loopcs-movable-threshold-measured), [fnlmain8](hard/hard-m7-fnlmain8.md#main-functional-pass-8-m7-fnlmain8-second-attempt-after-fnlmain7) |
| F001 | `Logo_fade_setup` | logo/main_80011A64 | EXT | Two word stores cross separate globals with no owning object; the record experiment (0 lines) shrinks the neighbours (demotion forbidden) and is a setup-only overlapping view [P5]; byte-reset order gives 10 lines at 496/480 B. | **done, PS1-exact**: PS1EXACT(M27 wide-store) `ab74ea4597` (lane commit `b04f2914cd`) | [fnlstage11](hard/hard-m7-fnlstage11.md#stage-functional-pass-11), [nearretry4](hard/hard-m7-nearretry4.md#near-row-retries-d) |
| F006 | `Screen_curtain_draw` | main/game_states | EXT | Matches only through a cast view of `Game_work` +8; the typed member costs 36 lines; F006-Q1 answered keep FUNCTIONAL (user 2026-12-05); a second declaration at that address fails FP7-Q1; m7-mainshape1 measured the byte-identical x4 form (a local index into a hand cast view of `Game_work`, [P5]), not landed (decomp branch, `hard-m7-mainshape1.md`). | **done, PS1-exact**: `PS1EXACT(P5 / F006-Q1)`, two arms (m7-ps1exact6, ZERODIFF-Q1 (b), `d57d68301d` (lane commit `c001893748`)) | [fablepass13](hard/hard-m7-fablepass13.md#f006-screen_curtain_draw) |
| F025 | `Cd_supervise` | main/cd_loader | EXT | The matching scalar extern changes the real array extent, refused by D1 [M6]; allocation and the retained `Cd_result` base remain (permuter 19). | **done, PS1-exact**: `PS1EXACT(FM8-R R1 / M6)`, two arms (m7-ps1exact6, ZERODIFF-Q1 (b), `4e2a94b0e5` (lane commit `417ed20eea`)) | [fnlmain4](hard/hard-m7-fnlmain4.md#findings-in-inventory-order), [promo5](hard/hard-m7-promo5.md#read-no-new-idea-kept-as-their-newest-rows) |
| F114 | `Pool_flush_pending_frees` | main/pool_bearing | EXT | Matches only with scalar asm-label aliases over array storage (FM8-R R1 refused, [M6]/[P5]). | **done, PS1-exact**: `PS1EXACT(FM8-R R1/M6)`, two arms (m7-ps1exact6, ZERODIFF-Q1 (b), `90200ce59f` (lane commit `0c98ba6664`)) | [fnlmain8](hard/hard-m7-fnlmain8.md#main-functional-pass-8-m7-fnlmain8-second-attempt-after-fnlmain7) |
| F174 | `Stg_spawn_pass_class21` | st09/tile_triggers_and_shootables | EXT | The 0-line form lets a signed kind byte index before the two-object turn table [M6]/[P5]; refused, original body restored. | **done, PS1-exact**: PS1EXACT(M6/P5) at `b742601b84` (lane commit `6c258da9c9`) | [ovlpromo5](hard/hard-m7-ovlpromo5.md#dispositions) |
| F161 | `Stg_entry_setup` | st07/attract_demo | RECT | The byte-identical form reads word 7 of the seven-word `D_80105658` (bound overrun, never FAKEMATCH); explicit area-7 handling measured 35 / 28 lines at 368 B. | **done, PS1-exact**: PS1EXACT(P5 bound-overrun/M5 F354/M27/M15) body at `f08ca59fd1` (lane commit `8256109004`) | [framesib2](hard/hard-m7-framesib2.md#m7-framesib2-r1-lane6-frame-sibling-and-carry-temp-rows-allowed-devices-edited-bodies), [retry34d](hard/hard-m7-retry34d.md#measured-tries) |
| F104 | `Effect_draw_queued_sprites` | main/model_tables | SEQ | The byte-identical body needs three `PS1_RESIDUE` reads of unset locals; FP5-Q5 answered (c) keep FUNCTIONAL (user 2026-12-01); all 32 GTE wait subsets gave the same result. | **done, PS1-exact**: `PS1EXACT(FP5-Q5 / P5 unset-local)`, two arms (m7-ps1exact6, ZERODIFF-Q1 (b), `d091ab334a` (lane commit `dd09cbca56`), layout tag `6bbd5bf709` (lane commit `a51079b52d`)) | [fablepass5](hard/hard-m7-fablepass5.md#questions-for-the-user), [gtewait1](hard/hard-m7-gtewait1.md#m7-gtewait1-r1-the-gte-one-statement-lever-on-five-functional-mesh--model-draw-functions-fsw1-w6) |
| F116 | `Nearobj_collide_pairs` | main/nearobj_collide | ABI | The plain-link match needs four changes the rules refuse (two-argument call to the final F118, numeric timer address, absolute count extern, flag view). | **done, PS1-exact**: `PS1EXACT(M11 / M10 / P5 / FM8-R R1)`, two arms (m7-ps1exact6, ZERODIFF-Q1 (b), `908b847afa` (lane commit `d0407d1372`), ID mask `96b781cc92` (lane commit `85342269f4`)) | [opusswarm2](hard/hard-m7-opusswarm2.md#f116-main-nearobj_collide_pairs-416-b-worker-w2), [fp6sa1](hard/hard-m7-fp6sa1.md#further-rows-that-hold-the-address-by-number) |
| F135 | `Stg_scene_step_start` | st02/opening_flight_scene | ABI | Admitted forms stop at 3 lines (796/792 B); 0 needs the stale third argument of `Cd_enqueue_2`, kept out by F135-Q1 (b) [M7]/[P5]. | **done, PS1-exact**: PS1EXACT(M7/P5 incompatible-call) `c77f2e80d1` (lane commit `b71df38ef3`) | [fableswarm2](hard/hard-m7-fableswarm2.md#f135-st02-stg_scene_step_start-792-b-worker-w6-stays-functional) |
| F152 | `Stg_hit_spin_step` | st05/stage_objects | SEQ | 23 -> 0 only with an unruled device: the comma plus parked zero (lacks a P5 ruling); cancelling arithmetic, the other route to the zero updates, is refused by D2; best admitted form 2 lines. Added after the closerows1 review (P3, orchestrator 2026-12-17 02:0x). | **done, PS1-exact**: PS1EXACT(M1 D2) `1db6aaab0f` (lane commit `91578c5a27`) | [fableswarm2](hard/hard-m7-fableswarm2.md#f152-st05-stg_hit_spin_step-980-b-worker-w5-stays-functional), [tail-census](hard/tail-census.md#refused-access-or-store-sequence-seq) |
| F165 | `St09_init_ground_offset_actor` | st09/ground_attacker | COPY | Word aliases restore the clear schedule; the negative slot comes only from signed PS1 address arithmetic, which establishes no containing allocation or field owner [P5/M34] (no ruling); caching the slot leaves 6 lines. Added after the closerows1 review (P3, orchestrator 2026-12-17 02:0x). | **done, PS1-exact**: PS1EXACT(P5/M34) at `76ddc9f1e1` (lane commit `56fe6f5be9`) | [fnlstage7](hard/hard-m7-fnlstage7.md#private-matches-and-carried-rulings), [stgpromo5](hard/hard-m7-stgpromo5.md#dispositions), [tail-census](hard/tail-census.md#transfer-width-and-partial-overlap-copy) |
| F100 | `Score_records_init` | main/memcard_save | EXT | Form (e) of cgen1b: `a` and `zero` typed, `b` and `c` through a flat word index over the `Rec16` records (`((u32 *)D_800C1B94)[i * 4 + 1]` / `[i * 4 + 2]`), loop 2 in the target's store order: MATCH, `make check` green, whole-build byte identity; refused as a cast word view across typed records ([M34], the 11-03/11-04 cast-word rulings). Best admitted typed form 34 lines (seven more 42, permuter `4qt5e47i` no hit). Moved from Final after the tailfinal1 review (P2, m7-tailfinal1fix1). | **done, PS1-exact**: PS1EXACT(M34) `50eb1425fd` (lane commit `e73032e546`) | [cgen1b](hard/hard-m7-cgen1b.md#m7-cgen1b-r1-codegen-census-retries-functriage1-blocker-class-codegen--codegenptrorder), [cgen1b ruling](hard/hard-m7-cgen1b.md#m7-cgen1b-r2-review-fixes), [fablepass3](hard/hard-m7-fablepass3.md#fable-pass-3-m7-fablepass3-batch-310-of-the-functional-rows-21-100-lines-off), [fnlcensus1](hard/hard-m7-fnlcensus1.md#recorded-refused-exact-forms) |
| F057 | `Camera_build_orbit_matrix` | main/camera | EXT | Private linked MATCH 880/880 B with an asm-label alias of `D_800A39F0` and the `[0]` store reordered; asm-label aliases refused (FM8-R R1, user 2026-11-30); closerows3's round (two F1 forms) no match. | **done, PS1-exact**: `PS1EXACT(FM8-R R1)`, two arms (m7-ps1exact6, ZERODIFF-Q1 (b), `c6f43ec1ba` (lane commit `84f3194e8c`)) | [fnlmain8](hard/hard-m7-fnlmain8.md#main-functional-pass-8-m7-fnlmain8-second-attempt-after-fnlmain7), [fnlmain8 FM8-R](hard/hard-m7-fnlmain8.md#ruling-proposals-ruled-user-2026-11-30-fm8-r), [closerows3](hard/hard-m7-closerows3.md#hard-m7-closerows3-one-hand-round-on-five-close-census-rows-tailplan-q1) |
| F121 | `Actor_test_pool_room` | main/fog_chase | EXT | Private linked MATCH 244 B with four word aliases over the count bytes and a typed pool alias (FM8-R R1, refused); closerows3's `wordsyms-offset` 42 lines. | **done, PS1-exact**: `PS1EXACT(FM8-R R1)`, two arms (m7-ps1exact6, ZERODIFF-Q1 (b), `c905b40eed` (lane commit `085cd0c2c7`)) | [fnlmain8](hard/hard-m7-fnlmain8.md#main-functional-pass-8-m7-fnlmain8-second-attempt-after-fnlmain7), [closerows3](hard/hard-m7-closerows3.md#hard-m7-closerows3-one-hand-round-on-five-close-census-rows-tailplan-q1) |
| F087 | `Moji_cmd_call_selected` | main/collide_moji_hud | CALL | Byte-identical only with `Sce_flag_set` declared with a result; the callee is `void` and none of 591 calls reads one ([M11]/[P5]). | **done, PS1-exact**: PS1EXACT(M11/P5 incompatible-call, bound-overrun) `834c7b6ad9` (lane commit `5bfdfb13aa`) | [closerows2](hard/hard-m7-closerows2.md) |
| F213 | `St17_cursor_effect_start` | st17/orbit_actor | CALL | Byte-identical only with a five-argument call of a callee that reads six (outside [M43]). | **done, PS1-exact**: PS1EXACT(M7/P5) at `aec2188abf` (lane commit `98026dfd0c`) | [closerows2](hard/hard-m7-closerows2.md), [fablepass13](hard/hard-m7-fablepass13.md#f213-st17_cursor_effect_start) |
| F229 | `Stg_colour_fade_step` | st1a/boss_and_shots | CALL | Byte-identical only with a `void` callee declared to return a value ([M11]/[P5]). | **done, PS1-exact**: PS1EXACT(M11/P5) at `e6b8ac5d33` (lane commit `03b8234955`) | [closerows2](hard/hard-m7-closerows2.md) |
| F230 | `Stg_colour_fade_step_alt` | st1a/boss_and_shots | CALL | As F229 (identical asm). | **done, PS1-exact**: PS1EXACT(M11/P5) at `e6b8ac5d33` (lane commit `03b8234955`) | [closerows2](hard/hard-m7-closerows2.md) |
| F131 | `Stg_scaling_object_init` | st00/ruin_objects | SEQ | Moving the f08 read above independent stores reached zero; the retention ruling refuses that reorder [M26]. closerows1 recorded it as "final: no untried lever". | **done, PS1-exact**: PS1EXACT(M26) `98acbbe291` (lane commit `52907e5759`) | [closerows1](hard/hard-m7-closerows1.md), [neonmatch1](hard/hard-m7-neonmatch1.md#st00-stg_scaling_object_init-the-neon-statement-order-m7-neonmatch1) |
| F177 | `Stg_woods_boss_step_circle` | st0a/woods_boss | COPY | `u32-all-calls` 0/0 at 1092 B: the fourth coordinate passed as an ignored word argument (a private view with no shared layout contract, [P5]). closerows1 recorded it as "final: no untried lever". | **done, PS1-exact**: PS1EXACT(P5/M15) at `f43d113ad1` (lane commit `0e6c037c57`) | [fnlstage7](hard/hard-m7-fnlstage7.md#stage-functional-pass-7), [closerows1](hard/hard-m7-closerows1.md) |
| F210 | `St14_step_walk_and_turn` | st14/boss_and_lake_group | CALL | An int-returning private alias of `Actor_move_by_heading` differs only in the `jal` symbol names; the callee returns nothing (f210ret1), so [M11]/[P5] refuse it (W4 ruling, user 2026-12-05). closerows1 recorded it as "final: no untried lever". | **done, PS1-exact**: PS1EXACT(M11/P5) at `a38d5dc288` (lane commit `03767ef0da`) | [opusswarm2](hard/hard-m7-opusswarm2.md#f210-st14-st14_step_walk_and_turn-1076-b-worker-w4), [f210ret1](hard/hard-m7-f210ret1.md#result) |
| F146 | `Stg_init_support_choice_actor` | st05/leashed_route_actors | COPY | Byte-identical with the direct struct assignment and no snapshot local: the overlap-safe snapshot dropped ([P5]); closerows3 fix round: no untried lever. | **done, PS1-exact**: PS1EXACT(P5 overlap) `eaaf7974ca` (lane commit `fe2a0d56a7`) | [closerows3](hard/hard-m7-closerows3.md#hard-m7-closerows3-one-hand-round-on-five-close-census-rows-tailplan-q1) |
| F182 | `Stg_aim_state_start` | st0b/effects_and_shots | RED | Byte-identical only with the duplicate position saves (`rowtab-two-position-words`, [M37 R2]); closerows3 fix round: no untried lever. | **done, PS1-exact**: PS1EXACT(M37 R2) at `72a271cc76` (lane commit `d00835993c`) | [closerows3](hard/hard-m7-closerows3.md#hard-m7-closerows3-one-hand-round-on-five-close-census-rows-tailplan-q1) |
| F189 | `Stg_aim_state_start` | st0d/boat_shop_scenes | RED | As F182. | **done, PS1-exact**: PS1EXACT(M37 R2) at `72a271cc76` (lane commit `d00835993c`) | [closerows3](hard/hard-m7-closerows3.md#hard-m7-closerows3-one-hand-round-on-five-close-census-rows-tailplan-q1) |
| F060 | `Stage_idx_apply_choices` | main/camera | SET | The doubled `do { } while (0)` around `k += 16` gives the exact form, refused under F060-Q1 (b); one hand round (handround3) best legal 56 lines at size. | **done, PS1-exact**: `PS1EXACT(M1 F060-Q1 / P5)`, two arms (m7-ps1exact6, ZERODIFF-Q1 (b), `dbc09262f5` (lane commit `b550ea87a8`)) | [f060fm1](hard/hard-m7-f060fm1.md#byte-identical-forms-not-committed), [handround3](hard/hard-m7-handround3.md) |
| F117 | `Nearobj_pick_screen_centre` | main/nearobj_collide | REG | `16_for_u32_plarr`: 0 real differences at 1,444 B, but only with the refused `__asm__` alias extern over `D_800B51B0` (or a shared retype); one hand round (handround3) ties at 40 lines; perm-hard 2 done. | **done, PS1-exact**: `PS1EXACT(FM8-R R1 / D7)`, two arms (m7-ps1exact6, ZERODIFF-Q1 (b), `fc301b7cee` (lane commit `3af4e7b740`)) | [nearobj1](hard/hard-m7-nearobj1.md#m7-nearobj1-r1-f117-nearobj_pick_screen_centre-srcmainnearobj_collidec-1444-b), [handround3](hard/hard-m7-handround3.md) |
| F234 | `Stg_place_owner_orbit_sprite` | st1a/effects | ADDR | The `SceneIdView` `u16` member over two scene bytes ([M34], OF8-Q1 (c)): 12 lines, names only; one hand round (handround3) best legal 16 lines at size; perm-hard 2 done. | **done, PS1-exact**: PS1EXACT(M34 scene view) at `ec1767c06b` (lane commit `a23d553755`) | [opusform8](hard/hard-m7-opusform8.md#the-exact-form-not-committed-it-needs-the-view-m34-refuses), [handround3](hard/hard-m7-handround3.md) |

## LOGO

### `Logo_strip_get` (was func_800110EC, `src/logo/main.c`, 0x70 bytes): RESOLVED, MATCHING since m7-swfix17

**Resolved (m7-swfix17):** the C below with the halfword read through the literal address
`(u8 *)MEMMAP_PTR(LOGO_STRIP_BUF + 6) + off` instead of the symbol `D_80100006` matches (the form that matched main's
`Stage_idx_damage` through `STAGE_IDX`): cc1 puts the shifted index first in the `addu`, as the original does. The notes
below are the history.

Best: **1 differing line** (`tools/diff.py` score 10), permuter base score 10; 45k iterations (about 20 min, `-j3`)
found nothing better. Everything matches except the operand order of one addition that forms the address of the
header halfword: in the original the register holding the shifted index is the first source operand and the base
address the second, and cc1 emits them the other way round.
The C that gets there:

```c
if (D_80059BD0[D_80059C04] == 0) return 0;
off = D_80059C04 << 15;
*arg1 = off + 0x80100000;
*arg0 = (D_80059C04 << 15) + 0x80100000 + (*(u16 *)((u8 *)&D_80100006 + off) << 5);
return 1;
```

with `extern u8 D_80100006;` (the symbol splat named at the header halfword, so the object carries the same
relocation). Tried without effect on that one line: `off + &sym`, `&sym + off`, `(u32)` and `(s32)` casts, array
indexing, a `u16 *` temporary, the sum in the other association orders (they change the register allocation and
score 300 or more worse). What made the rest match: the early `return 0` (branch shape), the shared
`0x80100000` constant and `(idx << 15)` computed twice, once before and once after the store through `arg1`.

### func_80011DA8 (`src/logo/main_80011A64.c`, the fade-in setup)

Matches byte for byte (permuter score 0) as C, but only with a type pun, so it stays `INCLUDE_ASM`. The function
starts the intro state machine by setting the state words at 0x80059C50 and 0x80059C54 (two word stores of 2 and 0),
then loads two images and builds the 160 quad primitives and the 10 draw-mode primitives. The word stores cover
four bytes each, while the other state handlers (`func_80012094`, `func_800121D8`, `func_80012264`,
`func_80012300`, `func_800125E8`) read and write single bytes at offsets 0 and 1 of both words. Declaring each word as
a union of a word and four bytes (the valid-C model) breaks those handlers: cc1 keeps the address of a nonzero
interior offset in a saved register and shares it across uses, where the original forms a fresh high/low address
pair for every access (the original bytes behave like separate variables). Toy tests with a struct, a byte array, a
`volatile` union and an array-of-struct base all shared it; a lone access is not shared, two or more are. So the
byte handlers only match with separate byte globals, and the word stores then overwrite parts of other objects.
Fix later, together with the symbol pass: it needs either the real layout of this state (the original source of these
bytes) or a way to stop cc1 sharing the interior address. Not FUNCTIONAL either: the pun is exactly what the rule
against overlapping accesses rejects.

### func_800177CC (`src/main/cd_loader.c`, 0x14 bytes)

FUNCTIONAL since decomp7-r1 (`NON_MATCHING` C zeroing first..last inclusive; the match state below stands).

Clears memory a word at a time from a start pointer up to and including an end pointer: a word store of zero, then a
branch that compares the end pointer with the start pointer's old value, with the pointer increment in the branch delay
slot. The closest C is `do { *first = 0; } while (last != first++);` (`u32 *first, *last`), which cc1 compiles with an
extra copy of the pre-increment pointer (24 bytes against 20; score 105-110). Also tried: `while (first++ != last)`,
`for (;;) { *p = 0; if (p == last) break; p++; }`, `first <= last` and `first != last + 1` loops, a separate
pointer variable and a `register` pointer (all 24-40 bytes). The permuter (6 minutes, about 9000 iterations, `-j3`)
never got below 105. Probably the original is a different construct (an inline or macro with a count or end
pointer) that avoids the post-increment copy.

### func_80031930 (`src/main/stage_sounds.c`, 0x58 bytes)

Both free one slot of a table of 0x10C-byte records and update a bitmask: the slot's index (argument minus the table base,
divided by 0x10C, unsigned) selects a bit counted from the top of a word; the bit is set in a status word, the status word
is then masked with a second word, and the record's first byte is cleared. The two functions differ only in the three
globals (`Pool_child_effect_records`/`Pool_child_effect_pending`/`Pool_child_effect_in_use` and `Pool_class60_records`/`Pool_class60_pending`/`Pool_class60_in_use`). The original builds the status
word's address separately for the read and for each of the two writes (the final write repeats it) and the mask word's
address for its read. `tools/diff.py func_80031930 -G 0` and `tools/diff.py Pool_defer_class60_free -G 0`: MATCH with the two words
declared as plain scalars (`extern s32`) and the table base as `extern u8 Pool_child_effect_records[]` (indexing and the unsigned
division as `(u32)(arg0 - base) / 268`). At `-G32` the scalars are small-data-relative (8 differing lines, 72 bytes
against 88), and the incomplete-array form (`extern s32 Pool_child_effect_pending[]`, accessed as element 0) stays absolute but cc1 builds
the status word's address once and reuses it for the read and both writes (13 differing lines, 84 bytes against 88). Also
tried at `-G32` on `func_80031930`: volatile words, a constant-address cast expression instead of a declaration, a
temporary for the intermediate value, and reading the mask into a local first (11 to 17 differing lines). None of the
declaration and expression forms tried matched at `-G32`; `-G64` was not run. An undiscovered declaration form or original
translation-unit configuration remains possible. Same cause as the other `-G32` entries here; keep both as
`INCLUDE_ASM`.

### Pool_defer_class60_free (`src/main/stage_sounds.c`, 0x58 bytes)

Near-copy of `func_80031930` (same file) with different globals; same findings and status as that entry. Keep as
`INCLUDE_ASM`.

### func_800175FC (`src/main/game_states.c`, 0x18 bytes)

Builds the constant address 0x80098B44 in the first argument register (high half, then a separate or-in of the low half),
loads a word from it straight into the stack-pointer register, waits one slot, and returns. The ordinary read forms tried
did not match: they folded the constant into the load (small-data-relative or a split high half) and did not update the
stack pointer. Tried, all with the stack pointer as a local register variable and the address as a
pointer variable pinned to the first argument register: plain, volatile-cast and volatile-declared reads, a pointer to
pointer, and a temporary in between. Best result: 1 differing line (100 score, 20 bytes against 24): the address build and
the load into the stack pointer match, but cc1 emits no filler slot after the load, where the original has one. Without
pinning the pointer, cc1 loads through the stack pointer itself (4 differing lines). None of the forms tried matched. An
undiscovered form or original translation-unit configuration remains possible (the original may be hand-written
assembly). Keep as `INCLUDE_ASM`.

Current status (decomp8): FUNCTIONAL, an empty `NON_MATCHING` body (native no-op) in `src/main/game_states.c`; same status, saved-word difference and `PC_HOOK` recommendation as `func_800175D8` below (it is the restoring half of that pair).

### Nearobj_mask_clear (`src/main/nearobj_slots.c`, 0x28 bytes): RESOLVED, MATCHING since the -G0 cut (m7-userpath30 r1)
**Resolved.** The user approved the -G0 block on 2026-10-12 (D1, `docs/compiler.md`, "D1 amendment, 2026-10-12 (sixth)"): `Nearobj_slot_take`..`func_800358E8` (0x8003545C..0x800358F0) moved out of `nearobj_collide.c` into `nearobj_slots.c`, built at `-G0`; `func_80034EB8` (uses `$gp`) stays in `nearobj_collide.c` (-G32) and the rest of the old file's tail went to `fog_chase.c` (-G32). With the scalar `extern s32 Nearobj_slot_mask;` and `Nearobj_slot_mask &= ~((1u << 31) >> id)` the function is MATCH; an added `& 31` made it 44 B (and broke the ELF link), the bare shift matches. The text below is the history from before the cut (m7-userpath29).


Clears one bit of a global word: the argument selects a bit counted from the top (the top bit shifted right by the
argument), and the word is read, masked with the inverse of that bit and written back. The original builds the global's
address (`Nearobj_slot_mask`) separately for the read and for the write-back, and the read's address build comes after the
shift. `tools/diff.py Nearobj_mask_clear -G 0`: MATCH with `extern u32 Nearobj_slot_mask;` (plain scalar) and
`Nearobj_slot_mask &= ~(0x80000000 >> n);`. At `-G32` and `-G64` that scalar gives 4 differing lines (32 bytes against 40; the
word is small-data-relative, since the maspsx extern patch makes a small scalar extern small-data-relative). The
incomplete-array form (`extern u32 Nearobj_slot_mask[]`, accessed as element 0) stays absolute but cc1 builds the address once
and reuses it for read and write (11 differing lines, 36 bytes against 40); a temporary for the mask, a temporary for the
loaded value, a volatile-declared array, a plain pointer variable and an aggregate declaration (a struct with an array
member, not evidenced) gave 7 to 11 differing lines. The best form (read through the array, write through a
constant-address cast) matches the code but not the relocation of the write (2 differing lines; the write uses the
numeric address instead of the symbol), so it is not a match. None of the declaration and expression forms tried matched
at `-G32`; the permuter was not run (no form was near enough on the relocation). An undiscovered declaration form or
original translation-unit configuration remains possible. Same cause as `func_80031930`; keep as
`INCLUDE_ASM`. (3 callers.)

### func_80017820 (`src/main/cd_loader.c`, 0xC bytes)

**Resolved (m7-asmmacro1):** MATCHING through `PS1_SP_BELOW` (`include/ps1ops.h`), inline asm allowed for this function by the user ruling of 2026-11-07; the text below is the history.

Returns whether the stack pointer is below the first argument (an unsigned compare of the stack-pointer register against the
argument, result in the return register), with a filler slot after the return. With the stack pointer as a local register
variable, the code is the right compare, but cc1 moves it into the return's delay slot (8 bytes against 12, 2 differing
lines) where the original keeps the compare before the return and a filler slot after it. Tried: the stack pointer compared
below the limit directly, and the same compare with the operands reversed, each returned directly, through a `u32`-returning signature, through an `int` temporary, through an `if` returning 1
or 0, through a copy of the register variable, and a volatile-declared register variable (which adds a frame adjustment,
20 bytes, 2 differing lines). None of the forms tried matched; the permuter was not run (the difference is delay-slot
scheduling, which no tried expression form changed). An undiscovered form or original translation-unit configuration
remains possible (the original may be hand-written assembly). Keep as `INCLUDE_ASM`.

### Pool_defer_classC0_free (`src/main/stage_sounds.c`, 0x58 bytes)

Same routine as `func_80031930` (same file) for a table of 0x24-byte records: the slot index (argument minus the table base
`Pool_classC0_records`, divided by 0x24, unsigned) selects a bit from the top of a word; the bit is set in a status word
(`Pool_classC0_pending`), the word is masked with a second word (`Pool_classC0_in_use`), and the record's first byte is cleared. Same findings
as that entry. `tools/diff.py Pool_defer_classC0_free -G 0`: MATCH with the two words as plain scalars (`extern u32`), the table
base as an incomplete array, and `(u32)((u8 *)arg0 - (u8 *)Pool_classC0_records) / 36`. At `-G32` the scalars are
small-data-relative (8 differing lines, 72 bytes against 88; `-G64` identical), the incomplete-array form (element 0) builds
the status word's address once (13 differing lines, 84 bytes against 88), and a volatile-declared status array gave 17
differing lines (92 bytes). A pointer subtraction on the record type instead of the byte-difference cast produces a signed
division sequence (27 differing lines). None of the declaration and expression forms tried matched at `-G32`. Keep as
`INCLUDE_ASM`.

### func_800175D8 (`src/main/game_states.c`, 0x20 bytes)

Counterpart of `func_800175FC` (same file): stores the stack pointer to the word at 0x80098B44, then loads the
stack pointer with 0x1F800400 (scratchpad top), and returns. The original builds the store address in the first argument
register with a separate high and low half, has a filler slot after the store, and builds the new stack pointer value in
two steps. Tried: the stack pointer as a local register variable, stored through a constant-address cast and through
`MEMMAP_PTR`, then assigned `SCRATCHPAD(0x400)`, with and without an empty volatile statement that reads the variable. Best
result: 6 differing lines (score 380, 20 bytes against 32): cc1 folds the constant into the store (small-data-style split
high half), emits no filler slot, and moves the last half of the new value into the return's delay slot. None of the forms
tried matched; the permuter was not run (the differences are address-build and scheduling, not expression shape). The
original may be hand-written assembly. Keep as `INCLUDE_ASM`.

Current status (decomp8): FUNCTIONAL. `src/main/game_states.c` has an empty `NON_MATCHING` body (a native no-op) with this entry's `INCLUDE_ASM` in the `#else`, so the matching build is unchanged. The original saves the stack pointer in `Stack_scratchpad_saved_sp` and switches to the scratchpad stack (0x1F800400); its partner `func_800175FC` restores the pointer. The no-op is an intentional machine-state difference, not RAM equivalence: `Stack_scratchpad_saved_sp` is not written and the scratchpad stack is never used (no other reference to the saved word was found in the main and overlay assembly; the call sites use no return value). The `NON_MATCHING` no-ops also run in the PS1 non-matching build (`make nonmatching-check`), not only in the PC build. `Stack_scratchpad_saved_sp` is outside the excluded stack range of `config/pc_ram_excluded.yaml`; any comparison exception must be narrow and justified on its own, never a whole data page. Review r1 recommends making the adaptation explicit with a `PC_HOOK` boundary when the native runtime integrates, keeping the PS1 code.

### func_80017860 (`src/main/cd_loader.c`, 0xC bytes)

**Resolved (m7-asmmacro1):** MATCHING through `PS1_BREAK` (`include/ps1ops.h`; PC: fatal via `PC_HOOK(break_trap)`), inline asm allowed for this function by the user ruling of 2026-11-07; the text below is the history.

A single trap instruction, then the return with its filler slot: no arguments, no data. No C
construct found that makes cc1 emit it. An inline-asm statement with the instruction spelled out does not get through
maspsx (it rejects the two-operand form); a raw instruction word in an inline-asm statement matches byte-for-byte, but
that is not decompiled code (the PC build cannot use it), so it was not kept. Keep as `INCLUDE_ASM`; a proper
translation needs the origin of this trap (an abort-style stub) identified.

### func_800176A4 (`src/main/cd_loader.c`, 0x38 bytes)

FUNCTIONAL since decomp7-r1 (`NON_MATCHING` C, a do-while of four-word copies; the match state below stands).

Copies `count` blocks of 4 words (16 bytes) from the first argument's pointer to the second's, looping with a do-while (count is
not tested before the first pass). The original loads the four words of a block into four temporaries straight from the
source pointer (no copy of either pointer), stores them, then advances the source pointer, decrements the count and
branches, advancing the destination pointer in the branch's delay slot (the same tail as the matched word-copy loop
`func_80017684`). Tried, all do-while unless noted: a 16-byte struct assignment through `Block16 *` (`*dst++ = *src++`, also
with `s32 *` pointers cast at the use, with separate `src++`/`dst++`, a `while` loop and a never-used fourth argument): best
13 differing lines (score 285, 64 bytes against 56): cc1 first copies both pointers into fresh registers for the block
move and loads into different temporaries. Four explicit local temporaries with `src[0..3]` indexing or `*src++`, with
`src->w[i]` members, and with the pointers advanced as byte offsets: 15 to 23 differing lines (72 to 104 bytes), because the
loop optimizer then builds derived pointers for the later elements. The permuter (25 min, `-j3`, about 75k iterations on the
struct-assignment form) reported a best of 255 that just deleted the loop body, so it is not a match. None of the
forms tried matched. The original may be hand-written assembly or use a form not found.

### Memory_copy_blocks32 (`src/main/cd_loader.c`, 0x58 bytes)

FUNCTIONAL since decomp7-r1 (`NON_MATCHING` C, a do-while of eight-word copies; the match state below stands).

Counterpart of `func_800176A4` (same file; see that entry) for blocks of 8 words (32 bytes). The original loads all 8 words
into 8 temporaries, stores all 8, then advances the pointers and the count like `func_800176A4`. A 32-byte struct
assignment (`Block32 *`, `*dst++ = *src++`) gives two groups of four loads and stores with pointer copies in front (22
differing lines, 96 bytes against 88), so a single group of eight is not what cc1's block move produces; eight explicit
local temporaries with indexed loads and stores gave 28 differing lines (116 bytes). The permuter was not run on this
function (it would repeat the `func_800176A4` search). Keep as `INCLUDE_ASM`.

m7-mainsecond3 (2026-10-28), no match: indexed `s[0..7]` loads and stores in a do-while, `s++` / `d++` steps, a 32-byte struct copy,
a `while` loop and the placement of `blocks--` at the top or the bottom: best 22 differing lines, 96 against 88 bytes (the struct copy);
the others 25 to 37. In every form cc1 strength-reduces the eight words into pointer copies (a second base `+0x1C` in `t2` / `t3`),
which the original does not have. Stays FUNCTIONAL.

### func_8001B89C (`src/main/cd_loader.c`, 0x2B0 bytes)

FUNCTIONAL since m7-cdseek-r1 (`NON_MATCHING` C: a `switch` on `Cd_state` with the fall-through 0..3 kept; the match state below stands).

The CD state handler for a seek/read request (states 0..3 of `Cd_state`, fall-through between them; it waits for the
ready status, then builds a filter and a position from the request record behind `Cd_cur_request` and issues three commands).
The dispatcher only matches as an if-chain with gotos (tests in the order 1, 0, 2, 3; a `switch` gives another tree), and
the front half matches that way. Not matching, best 21 to 31 differing lines. It needs the request-record reads
(word at +4 used twice, the 24-bit offsets at +8 and +12) to stay as separate loads in a fixed order, so the record
pointer is `volatile` and each field is read in its own statement; that form compiles to the right order but then (a) the
frame is 8 bytes larger than the original's (two more words of locals) and (b) the two file-table lookups use different
scratch values than the original. With the compiler flag `-fno-expensive-optimizations` the address-rebuilding half of
the function gets closer, but it still does not match (21 lines), and that flag is not enabled for the file. None of the
forms tried matched. Not a global-addressing failure (the file is `-G0`; the externs are scalar and array as in the
other functions).

With `-O2 -fno-expensive-optimizations` (a scratch compile of the whole file, not enabled for it; see `docs/compiler.md`,
"-fno-expensive-optimizations, observed and not adopted") the function reaches 8 differing lines (score 162): the second
file-table index goes in a named local (`bidx = b * 3`, found by the permuter), the 8-byte frame difference and one branch
delay slot remain.

### func_8001C95C (`src/main/cd_loader.c`, 0x150 bytes)

**2026-10-28:** a MATCH in a one-function file (`-G0` + `-fno-expensive-optimizations`, scalar `Cd_result`) was measured, not adopted: the scalar extern for an array object is UB (refused), and no array form matches (`docs/hard/hard-m7-d1lane1.md`, `docs/compiler.md` seventeenth amendment). Still FUNCTIONAL-NM in `cd_loader.c` as `Cd_supervise`. The text below is the history.

FUNCTIONAL since decomp7-r1 (`NON_MATCHING` C from `.team/ldr-b2-r1-noexp.c`, the state table called through `PS1_FN` on the `u32` entries; the match state below stands).

The per-frame CD supervisor: on an error flag it resets the drive, in the "reading" state it polls the status and, when
the sector position passes `D_800989B0`, either queues the next chunk (`Cd_enqueue_4_id`) or pauses the drive
(`Cd_pause_drive`); then it calls through the state table `D_80087680` with the current request's first word. Not matching
at the file's flags: 11 differing lines and 8 bytes too large (344 against 336). cc1 at `-O2` keeps the address of the
repeatedly used status byte `Cd_result` in a saved register across the calls, where the original rebuilds it before each
call. The C in `.team/ldr-b2-r1-noexp.c` **matches exactly** when the file is compiled with `-O2 -fno-expensive-optimizations`
(same `-G0`, the rest of the pipeline unchanged). The same flag makes `Cd_enqueue_2` (2 lines) and `func_80017684`
(1 line) fail, so the flag cannot simply be turned on for the whole file. Things that did not stop the hoisting at plain
`-O2`: `do { } while (0)` wrappers, `goto` forms, `for (;;) break`, `volatile` on the status byte. Only `-O1` or the flag
above did. This is a compiler-settings question (D1 territory), not a global-addressing failure. Options: a per-file
flag override for a split-out file, or leave as `INCLUDE_ASM`.

Under `-O2 -fno-expensive-optimizations` (scratch compile of the file, not enabled for it; `docs/compiler.md`,
"-fno-expensive-optimizations, observed and not adopted") this C **matches exactly**, the two compared variables being `u32`
(a signed type gives a signed comparison). It needs these externs next to the ones the file already declares (`Cd_error_flags`,
`Cd_drive_paused`, `Cd_mode`, `Cd_chunk_substate`, `Cd_state`, `D_800988D0`, `Cd_result`, `Cd_last_status`, `Cd_cur_request`,
`Cd_control_b_retry`, `CdReset` and the Cd callbacks):

```c
extern u32 Cd_play_sector;
extern u8 D_80098A9D[];
extern u32 D_800989B0;
extern u32 D_800989C0;
extern s32 Cd_current_chunk_range;
extern void (*D_80087680[])(void);
void Cd_enqueue_4_id(u32 id);

void func_8001C95C(void) {
    if (Cd_error_flags != 0) {
        Cd_drive_paused = 0;
        Cd_mode = 0;
        Cd_error_flags = 0;
        Cd_chunk_substate = 0;
        Cd_state = 0;
        CdSyncCallback(NULL);
        CdReadyCallback(NULL);
        while (CdReset(0) == 0) {
        }
    }
    if (D_800988D0 == 2) {
        Cd_control_b_retry(1, NULL, &Cd_result);
        Cd_last_status[0] = Cd_result;
        if (Cd_result & 0x20) {
            Cd_control_b_retry(0x11, NULL, &Cd_result);
            Cd_play_sector = CdPosToInt(D_80098A9D);
            if (Cd_play_sector >= D_800989B0) {
                if (D_800989C0 & 0x40000000) {
                    Cd_enqueue_4_id(Cd_current_chunk_range);
                } else {
                    Cd_pause_drive();
                }
            }
        }
    }
    D_80087680[*(s32 *)Cd_cur_request]();
}
```

The flag is not enabled for the file: it breaks `Cd_ready_cb_buffer` (64 differing words) and `Cd_enqueue_2` (2) in their
natural form, and `CD60` lies between `CC7C` and `CF98`, which want the flag, so no contiguous split exists.

### func_8001CC7C (`src/main/cd_loader.c`, 0xE4 bytes)

Starts a sector-by-sector read of file `arg0` (file table entry at `Cd_file_table`, 12 bytes each) into the buffer `arg1`:
sets the state bytes, converts the file's start address to a position, sets the remaining-size word from the entry,
installs `Cd_ready_cb_buffer` as the ready callback and issues the seek and read commands. The position conversion has to
take the table load directly as its argument while the same value is stored to `Cd_read_next_lba`; the original keeps it in a
scratch value across the store and the call, where cc1 keeps it in a saved register and moves it into the argument later
(best 7 differing lines under `-fno-expensive-optimizations`, 18 lines and 232 against 228 bytes at the file's flags). Tried: a `lba`
local, the assignment folded into the call argument, a different order for the two file-table reads. The permuter (10 min,
`-j3`, with `-fno-expensive-optimizations` to mirror the earlier finding) reached 120 of 340 (score) and was stopped.
None of the forms tried matched. Not a global-addressing failure.

Under `-O2 -fno-expensive-optimizations` (scratch compile, not enabled for the file; `docs/compiler.md`,
"-fno-expensive-optimizations, observed and not adopted") it reaches 7 differing lines (score 330): the original builds the
address of `Cd_read_loc` ahead of the file-table index arithmetic and cc1 places it after it, and the table load goes into
the position conversion's argument register directly in the original where cc1 moves it in the call's delay slot. The
permuter (two runs of 15 minutes, `-j3`) got no better than 120 of 330 with valid C.

m7-mainsecond3 r1 (2026-10-28), four more forms at the file's flags, none better: `Cd_read_loc` held in a `pos` local before the table load
(also after it), the two final calls passing `Cd_read_loc` directly, the assignment folded into the call (`CdIntToPos(Cd_read_next_lba = ...lba, ...)`) and
a `CdFileEntry *ent` pointer (31 lines). The first three give 22 differing lines, 232 against 228 bytes (score 1248): cc1 keeps `Cd_read_loc`,
`Cd_result` and `dest` in `s1`, `s0`, `s2`, where the original uses only `s0` (the table offset `file * 12`) and `s1` (`dest`), loads `Cd_read_loc` into
`a1` first of all and rebuilds both addresses before each later call. Left as `INCLUDE_ASM` (a functest would need the three CD calls mocked).

### Cd_ring_read_start (`src/main/cd_loader.c`, 0xE0 bytes)
**MATCHING since m7-farmperm3 (2026-10-23)**: a farm permuter best (score 10): the read position `Cd_read_loc` held in a local before the flag-clearing loop. The history follows.

FUNCTIONAL since decomp7-r1 (`NON_MATCHING` C; the ring flags are cleared by index; the match state below stands).

Same as `func_8001CC7C` for the ring-buffer reader: it first clears the ten ring flags `Cd_ring_flags` (filled from the
top with a byte pointer), resets the write index `Cd_ring_write_idx`, then sets up the position and size exactly like
`func_8001CC7C` and installs `Cd_ready_cb_ring` as the ready callback. Not matching: 21 differing lines, 8 bytes too large.
The clearing loop's induction values are allocated in the opposite order to the original's, and the file-table lookup has
the same scratch-value problem as `func_8001CC7C`. None of the forms tried matched (a pointer or an index for the loop,
the lookup before or after the loop, the assignment folded into the call). Not a global-addressing failure.

Under `-O2 -fno-expensive-optimizations` (scratch compile, not enabled for the file; `docs/compiler.md`,
"-fno-expensive-optimizations, observed and not adopted") it reaches 16 differing lines (score 725); the permuter (about
20 minutes, `-j3`) got to 185 of 725.

### func_8001BB4C (`src/main/cd_loader.c`, 0xCA4 bytes)

FUNCTIONAL since decomp7-r1: the typed rewrite in the file (record words as `rec[]`, the work block as `w[]`, `PS1_P` on every stored address, `Cd_*` names for the states 0..2 and 4) replaces the byte-order transcription below; the byte match was not retried. Its matching history stands.

The loader's chunk dispatcher: an outer switch on `Cd_state` (states 0 to 3: start the first read, wait, forward the
request, then the record reader), whose last state loops while the current sector's flag in `Cd_ring_flags` is 1, and
runs an inner switch on `Cd_chunk_substate` (ten sub-states: read a record header from the sector buffer `Cd_sector_ring`,
copy its fields into the work block at `Cd_chunk_work` per record type, upload image and sound data in chunks through
`LoadImage`, `func_800176A4`, `Memory_copy_blocks32` and the `SsVab*` calls, and count down `D_800C5608`). Three jump tables
(`jtbl_80010244`, `jtbl_8001025C`, `jtbl_80010284`) match in their own file now, so this is not a rodata block. First
attempt: a full transcription of the function compiles to 3232 bytes against 3236 and reaches 238 differing lines (of
about 810 words); the best form is kept outside the repository (`.team/ldr-b3-r1-bb4c-best.c`, local). What that form
established, each step reducing the count (392, 308, 277, 267, 258, 238): the loop-invariant pointers (the work block and
the two derived pointers at +8 and +0x1C) and the constant 1 are hoisted as in the original once the work block is
reached through a pointer variable assigned at the top of the loop body (not before the loop); the `D_800C1CC8`-family
byte tables need to be 2-D arrays of 8-byte rows (separate elements of one extern array, not byte offsets) or cc1 hoists
their addresses too; the record pointer needs two variables, one used up to the first switch and for the `+ 0x100` data
addresses, a copy for the field reads inside the per-type cases (the original keeps both, in different registers);
the texture-page arithmetic (`y + ((y & 0x100) >> 4) - 0xF0 - (y & 0x100)`) matches only as three statements on an
unsigned variable (a single expression is re-associated by cc1); the `Cd_image_rect` rectangle goes through a local pointer
assigned in each case; `D_800C5608` is decremented through a pointer (that makes cc1 share the tail between cases as
the original does). Still off in that form: the record pointer and the first index in different registers than the
original in every per-type case (one cascade of register assignment), the order of a few stores around the delay slot
of the first comparison in type 1, and the copy loops of the two data-upload states (branch sense and loop rotation).
None of the forms tried matched in the first attempt.

Second attempt (bb4c-r1): 244 differing lines in this build for the first form, 88 for the best (3244 bytes against
3236); the best form is kept outside the repository (`.team/bb4c-r1-best.c`, local). Steps that reduced the count (244,
243, 237, 146, 135, 128, 121, 113, 97, 95, 88): the sector buffer `Cd_sector_ring` reached through a function-level pointer
assigned at the top of the loop body, next to the work-block pointers (the hoisted loads then come out in the original
order); in type 1, the store of the field at +40 before the two stores of zero (a store to a scalar global is not moved
past a store through an in-struct pointer, so source order decides); the three inner conditions written as
`(u32)w[0] >= 0x800` with the large-chunk branch first and the copy loop in the else branch (the biggest single step,
244 to 146 together with the previous one); every sector address written as `(u8 *)((Cd_ring_read_slot << 11) + (s32)buf)`
(operand order of the sum follows the cast form); in type 3, the field at +24 stored before the zero stores and the
rectangle size stores; the tail of inner case 1 decrementing `D_800C5608` through a pointer and testing the same
pointer; `D_80098AD4` declared as a flat `s32` array and indexed through a byte-offset cast (`* 8`), with cases 7 and 8
written as chained assignments (`D_800C5614 = table[...] = value`, the table store second in source order): cases 7 and
8 then match completely; in type 5, the store of the flag byte after the store of the VAB address; in types 4/9/10, the
computation of the second half before the constant store. `D_80098AD4` was retyped from a two-dimensional to a flat
array (it has no other user).

Tried without gain (each either no change or worse): separate variables for the second texture-page computation (153);
the global words `D_800C5618`/`D_800C561C` as array or union members (127; cc1 then shares one address register
across their uses); the rectangle pointer typed as `s16 *` for the whole function (124) or only in case 2 (98, 111);
a local for the VAB base constant (a variable assigned once is folded away; assigned in two places it stays a register
but the call argument is still rebuilt; 91); `for` loops for the copy loops, goto-rotated loops, declaration order of
the source and destination pointers, `u32 x` at case scope, a separate pointer for the field at +16, moving the
rectangle size stores around the counter pointer assignment: all same count.

Permuter (three runs, always `-j3` under `nice`, whole function scored, only wrapped regions mutated): run 1, case 0
declarations through the record pointer copy, case 1 body, and the types 4/9/10 index and page arithmetic, about 4 min
(stopped by hand to restructure; best score 1200); run 2, the same three regions after the
restructure, 30 min, best 905 against a base of 1145; run 3, the three copy loops, 30 min, best 1135 against 1145. The
low-scoring outputs of runs 2 and 3 are not usable: they move the rectangle width or height store into the
`v != -1` branch, or make a copy loop test a stale copy of the count, which changes behaviour; the behaviour-preserving
mutations did not change the differing-line count.

What remains at 88 lines, by cause: (1) about 45 lines, one register-assignment cascade in the types 4/9/10 and 1 paths:
the record pointer and the first index (the field at +12) sit in swapped registers relative to the original, and it
carries into the second texture-page computation (different registers for the page value and the shift amount);
(2) about 18 lines, the three copy loops (inner cases 1, 8, 9): the count and the destination pointer are in swapped
registers; (3) about 6 lines, in the types 4/9/10 `Cd_chunk_type == 10` path the constant store lands before the
multiplication result is read instead of after; (4) 4 lines, case 5: the VAB base address is rebuilt before the call
where the original keeps it in a register; (5) 2 lines, case 2: the original stores the rectangle x before loading the
next global, ours after; (6) the rest, branch-target and size consequences of the above (8 bytes of size difference).
None of the forms tried matched.

### Frame_vsync_cb (`src/main/game.c`, 0x28 bytes)

FUNCTIONAL since decomp7-r1 (`NON_MATCHING` C with the volatile count; the match state below stands).

The VSync callback: adds 1 to `Frame_vsync_count` (0x80098888) and returns it. Target code addresses the word by
its full symbol address three times (load, update-store, reload), each time building the address afresh: the word is **not** gp-relative.
Our `-G32` compile makes any `extern` scalar of at most 32 bytes gp-relative, so the usual forms do not reach it.
Best: **6 differing lines** (score 430, 32 bytes against 40) with `extern volatile s32 Frame_vsync_count;` (every access
gp-relative, in the same load, update, store, reload order; nothing else got closer). Tried: `extern s32` scalar (24 bytes, gp-relative); unsized
`extern s32 x[]` with `x[0]++` (28 bytes, the address built once and shared, no reload); the same volatile (a shared
base register, 7 lines); an `extern` struct of 36 bytes with the count as first member, volatile and not (shared base,
8 to 9 lines). Rebuilding the address for each access looks like a scalar the compiler emitted as a plain
symbol access (what -G0 does for every scalar); `src/main/game.c` mixes this with gp-relative functions
(`func_80011C90`, `Game_system_init`), so a per-file `-G0` is not the answer either. Not tried: the permuter (no near
match), a definition of the word in this file. Needs a compiler-flag insight, not a source reshuffle. The main loop
`func_80011C90` reads and zeroes the same word the same way, so the answer will probably serve both.

d1trial result (2026-10-02, `d1trial-r2`): the function **matches at `-G0` with `extern volatile s32 Frame_vsync_count;`** (2 differing lines
without `volatile`, 32 against 40 bytes), against 6 lines at `-G32` plain. So a matching C form exists at `-G0`; what is unresolved is the file
boundary: the function sits in the G/Z alternation of the first half of `game.c`, between neutral `Pad_double_tap_button` and gp `Debug_toggle_trap_flag`, so a `-G0`
adoption would need a finer cut of `game.c` (not adopted, `docs/compiler.md`).

### func_800177E0 (`src/main/cd_loader.c`, 0x18 bytes)

Fills words from `arg0` up to and including `arg1` with -1: the constant is hoisted into a register, the store is the loop
head, and the exit test compares the end pointer with the destination pointer **before** the increment (the increment
sits in the branch delay slot). Best: **4 differing lines** (score 115, 28 bytes against 24) with `do { *arg0 = -1; } while (arg1 != arg0++);`:
the post-increment compare is copied into a second register first, which also pushes the -1 into another register. Tried:
`while (1) { *arg0 = -1; if (arg1 == arg0) break; arg0++; }` (score 300, a branch on equality plus an unconditional jump); `*arg0++ = -1` with
`arg0 - 1 != arg1` (score 280, 32 bytes). The permuter (10 min, `-j3`, ~10,000 iterations) reached score 15 only with
a read of an uninitialised local, which is not valid C; the next best was 105. Needs the copy elided, not a source
reshuffle that has been found yet.

m7-mainsecond3 r1: now FUNCTIONAL with a functest (`src/pc/functest/func_800177E0.c`, mutant killed). Four more device-free forms
(`for (;;)` with a break, post-increment compare, end-pointer copy, `*p++` with `p - 1`) stay at 4 lines / 28 B. Farm permuter (8 cores,
9,839 iterations, 96 s) reached score 0 only with a different program (one store, then a loop that only advances the pointer): not
equivalent, so not usable.

Second pass on `Frame_vsync_cb` (decomp batch 2, 30 min box): cc1 itself does not decide this. For a `volatile` scalar at `-G32`
`return ++x;` already compiles to the target's shape in cc1's text (load, add, store, one reload); building the address
afresh for each access comes from `as`. Our `-G32` link turns it gp-relative because cc1 emits `.extern x,4` and our maspsx patch
(`tools/maspsx-patches/0001`) treats `0 < size <= G` as small, so the target needs an `.extern` that is absent, size 0 or above 32
while the access stays a plain scalar load. Everything that changes the size changes the access too: `extern volatile int x[N]`,
a struct, a union and a `*(volatile int *)&x` of an incomplete struct all give a load of the symbol's address plus a shared base register (9 lines
or more); `__attribute__((section))` on an extern is ignored. A definition in the unit is not an option (the symbol list
already defines it). So no source form for the `-G32` object exists that I found; the remaining explanations are in the
tooling: the original unit was not compiled at `-G32` (a `-G0`, or at least a threshold strictly below 4 bytes, `game.c` piece: hypothesis only, a 4-byte scalar is still gp-relative at `-G4` and `-G32` and absolute at `-G0` (reviewer's probe); its neighbours show
full-address access for most D_ symbols too; `func_80011C90` mixes both), which is a D1/segment-split question for the orchestrator, not
a source one. Not pursued: splitting `game.c` at this function with a `files:` `-G0` entry (new splat segment, changes the object
layout; decision gate).

## Stage-overlay duplicate families left (decomp5-r1)

### function-pointer dispatch on a state byte (largest family, ~554 asm copies in the stage overlays; an unsigned state byte at offset 8 or 9 of the record selects a four-byte table entry for an indirect call)
C matches (`extern void (*D_xxxx[])(StgRec *); D_xxxx[arg0->f08](arg0);`, `f09` for the other half): 265 of the 538
tried copies matched with the byte offset and 273 are the other offset or another shape. Not committed: every copy
adds an `extern` whose type contains a pointer, 277 new `extern-ptr` lint sites (C8) in `make pc-check`, each a
function-pointer table in ps1ram data. How the PC build names these tables (a `u32` field plus a function lookup, or
a native definition in `config/pc_native_data.yaml`) is the M6 function-address question (`docs/pc-port.md`, the
callback survey), not a per-function decision. Do it in bulk with `famapply.py --shape` once that is decided.
Update (d1amend r2): `PS1_FN(T, v)` now exists (`include/ps1ptr.h`): the table is a `u32[]` and the entry is called through
it, so these copies may convert without lint sites. Not converted yet.

### `func_80108828` (st03, 18 copies, 52 bytes), `func_80112968` (st00, 8 copies, 44 bytes), `func_801073A4` (st00, 7 copies, 76 bytes)
Several C forms tried (ternary, if/else, explicit casts, temporaries), each within a few lines of the target; no match
in the 45-minute box. Candidates for `tools/permute.sh`, which has not been run on them.

## Boot-rung batch (decomp6-r1): parked functions

Functions of the boot rung (`tools/pc/redux_fncov.py`, `rungs[0]`) that did not match inside the time box. Each entry gives
the state and the best C, so a later session can resume; every one is a **FUNCTIONAL candidate** (the behaviour is understood,
the C below is believed equivalent). Since the user's M7 decision 4 (2026-10-03) boot-rung functions that do not match are committed
FUNCTIONAL (`#ifdef NON_MATCHING` C, `INCLUDE_ASM` in the `#else`; equivalence checked against the asm by hand and by
`make nonmatching-check`; the RAM compare of the rung is marked pending in the comment, not done); these parked ones can follow once their
C is written against the landed declarations.

Per-function notes on the object models of the committed matches of this batch (review decomp6-r1, finding 3). An unsized `extern T x[]`
read as `x[0]` is a *model* that keeps a full `lui`/`lw` address in a `-G32` file; it is evidence neither of an original array nor of a compiler
flag. None of these matches changes the lower bound `-G >= 32`, rules out 64, or authorises a per-file override (`docs/compiler.md`).
- `Moji_work_stop_all`, `Moji_work_reset` (keep): they walk the five `0xC4` Moji records (`Moji_work_reset` also through strided views of the index and
  word fields, offsets and strides documented in the source). Real arrays/large aggregates; the scalar globals each touches (`D_80098A58` in
  the first, three in the second) are still gp-relative. No whole-function `-G0` explanation.
- `func_80064060` (keep, note): the four records and the handler table are real arrays. The separate `Frame_skip_scene_draw[0]` scalar model is provisional:
  the same object is also reached absolutely in the mixed-addressing start-up function `Game_system_init`, so its absolute use here is not
  independent proof of a `-G0` boundary.
- `func_8006471C` (keep, note): the mode byte is `Game_work + 0x5B`, a member of the known `0x210`-byte `Game_work`, not an original one-byte
  array; the table bases are real data objects. Four destination address words stay gp-relative in the same function.
- `func_8001A110`, `func_8001AE6C` (keep): both are in the approved `-G0` file `cd_loader.c`; strided sequence fields, command records and a
  code-address table in the first, a plain `u8 Sound_fade_step` (no `[]` hack) in the second. Neither is a `-G32` workaround, and `func_8001AE6C` is
  not an unsized-extern case at all. `Sound_queue_tail` (the sound queue's write end) was once an `extern u8 *` (8 host bytes over a 4-byte PS1 slot, which corrupted the queue on the PC: m7-a110); it is now a `u32` PS1 address read with `PS1_P` and written with `PS1_A`, and no longer a lint site.
- `Game_system_init` (keep, note): the pad/display objects, their interior aliases and the sine/cosine tables have aggregate/array evidence.
  The function mixes gp-relative `Frame_skip_put_env` with absolute objects (the earlier d1trial recorded this), so a whole-function `-G0` cannot
  explain it. The models of `D_800D9B00`, `Frame_skip_scene_draw`, `Frame_prim_bank` and `D_80098934` (sizes, extents) are **provisional**, not established.
- `func_80012E98` (keep, note): `Thread_current_slot` is the resident thread-slot address word, beyond the small-data window; its role is a fixed resident
  address, not a discovered array.
- `Game_display_setup`, `Game_buf_reset` (keep): two real display-buffer records; the interior `.draw` alias and the backward offset are PS1 layout.
- `Pad_update`, `Pads_update`, `Pad_double_tap_update`, `Pad_double_tap_button` (keep): typed pad records, accessed through record pointers; no
  scalar-extern flag dodge.
- `func_80012938`, `func_80012F78` (keep): scalar stores are gp-relative. `func_80012F78`'s PC blocker is resolved (entry below).
- `func_8001F740` (keep, note): `Game_stage` is a member of the known `Game_work`; the dispatch table is genuinely indexed. The absolute
  access of an aggregate member alone does not locate a new file boundary.
- `func_800133D8`, `func_80013420`, `Title_toggle_stage`, `func_8002037C`, `func_80067E18`: back to `INCLUDE_ASM` in the matching build, FUNCTIONAL
  in the `NON_MATCHING` build (entry below).

### Boot-rung FUNCTIONAL functions: the Z tail of `game.c`, `func_8002037C`, `func_80067E18`
FUNCTIONAL (committed `#ifdef NON_MATCHING`, `INCLUDE_ASM` in the `#else`); **matching needs the D1 file-boundary decision**.
- `func_800133D8`, `func_80013420`, `Title_toggle_stage` (`src/main/game.c`). They lie after `func_80012F78` in the Z tail whose cut window is
  `0x80012fa4..0x800131fc` (boundaries 0x80012fa4, 0x80012fc8, 0x80012fec, 0x800130d0, 0x8001319c, 0x800131fc; nothing picks one; `docs/compiler.md`,
  "D1 amendment, 2026-10-02", "Not adopted"). The d1trial measured `func_800133D8` as a MATCH at `-G0` with plain scalar externs and 6 differing
  lines at `-G32` plain; the unsized-extern form reached a byte match at `-G32` only by keeping the absolute address, which is the file-boundary
  question, not a source fact. The C: clear the 12-byte task record, start the main state loop at `func_80013420` (it dispatches on a state byte
  through a code-address table with `PS1_FN`); `Title_toggle_stage` is the title/stage toggle that stores `Game_stage`. Objects inside the gp window are
  plain scalars; the ones beyond it (`Game_stage`, `D_800C1B61/62/63/92`, `Pad_state_port1_edge`) are incomplete arrays only so the `NON_MATCHING` build
  links (a scalar is gp-relative and overflows `R_MIPS_GPREL16`).
- `func_8002037C` (**MATCHING since the tenth D1 amendment, 2026-10-19: `debug_text_clear.c` at `-G0`**, `docs/compiler.md`) and `func_80067E18` (`memcard_save.c`): scalar-only models (one-word objects, and in the first a code-less
  address word `Debug_text_queue_end = &Debug_text_queue`) at addresses that generated `D_` symbols name separately; that does not prove the original had separate
  objects. Neither claims a new `-G0` boundary. Matching needs independent object/aggregate evidence or the D1 decision.
  **`func_80067E18` is MATCHING since m7-farmperm3 (2026-10-23)**: the farm permuter's base score was 0, and with the four words as unsized `[]` externs (the
  2026-10-23 ruling, `docs/compiler.md` "Extern redeclaration") the plain build matches at the file's own `-G` with no boundary claim.
  `Title_toggle_stage` stays FUNCTIONAL too: the farm permuter's hit (m7-farmperm3) put the `D_800C1B92` store in a `do { } while (0)` block (8 differing lines without it), a
  scheduling device that is not accepted as MATCHING C (review 2026-10-23).
- Equivalence for all five: `make nonmatching-check` (main built with `-DNON_MATCHING`, the Redux boot smoke reaches the first stage); final by the
  boot-rung RAM compare (M7).

### func_80012F78 (`src/main/game.c`): PC blocker, resolved
MATCHING on the PS1 (byte-identical). The store of the thread routine into `D_80098158` is a **code address**. *Historical:* it was `PS1_A(fn)`, and
on the PC build `ps1_from_host` accepts only RAM/scratchpad data pointers (or null), so the native functions its callers pass (`func_80013420`,
`func_800155A4`, the stage code) made it abort before the thread switch (`ps1_from_host: host pointer ... is not inside ps1ram`); the `TODO(R4, M7
study G.1)` at the store asked for a native-function-to-PS1-address operation. *Resolved (m7-a110):* the store is `PS1_FN_ADDR(fn)`, which on the PC
is `pc_ps1_fn_addr` (the inverse of the R4 table's forward map) and on the PS1 is `(u32)(fn)`; `ps1_from_host` was not taught code pointers. The TODO
is gone from the source. The tier stays MATCHING (it describes the PS1 code; `make check` is the proof).

### Boot-rung FUNCTIONAL functions: the roots and the thread set (`src/main/game.c`)
FUNCTIONAL (decomp7-r1; `#ifdef NON_MATCHING`, `INCLUDE_ASM` in the `#else`). Matching state of each:
- `func_80011C90` (main loop, 0x274): best 14 differing lines. (1) the wait loop: the target loads the scratchpad byte before the loop and reloads the
  count inside; without `volatile` cc1 hoists the count, with it the count's address is hoisted too (the `Frame_vsync_cb` volatile-scalar problem, a
  compiler-flag/object-model question); (2) the scratchpad base registers are built after `Game_system_init` in the target; (3) `li a0,1` for `VSync`
  sits before the count clear. The `break 1,0` of the debug flag has no C form (a comment; a no-op on the PC).
- `func_80012BC4` (0xBC): register assignment of the first loop. `func_80012E10` (3 lines): operand order of the `OpenTh` arguments.
  `func_80012C80` (8 lines). The three also store/call code addresses (R4: a native function has no PS1 address; same blocker as `func_80012F78`).
- `func_800131FC` (0x70): near-match, register assignment and loop shape. `Boot_init_task` (9 lines): the original steps the loop through a pointer
  biased by 0xE. **RESOLVED (m7-swfix19): MATCHING**; the bias was ours, not the original's (the length byte stored through the indexed element
  before the pointer takes its address).

### Boot-rung FUNCTIONAL functions: `stage_sounds.c` and `memcard_save.c` (decomp7-r1)
- `Stage_main_step` (was `func_8001F23C`, 0x18C): **RESOLVED, MATCHING since m7-swfix18** (Game_work's bank and entry halfwords as StepWork fields, the bank read before the table, the clear loop counting down on `stage`; docs/hard/hard-m7-swfix18.md). Was: 23 differing lines; the target keeps the bank in `s0` and the stage in `s1` (ours the reverse) and reads `Stage_loaded_sound_bank`
  twice with separate `lui` (ours shares the address; a 0x40-byte struct pad that unshared it in a neighbour did not work here). Permuter best 625 from 793.
- `Stage_copy_halfwords` (was `func_8001F798`, 0x88): **RESOLVED, MATCHING since m7-swfix23** (every access as `Stage_halfword_copies[stage].field`, docs/hard/hard-m7-swfix23.md). Was: loop shape and an 8-byte frame (unused locals); the `StageCopy` array, three arrays with `stage * 3`, with and without a dummy
  `u8 pad[8]` all missed the frame and the load order.
- `func_80031AA4` (0x148): 94 differing lines. Every access of the target is a full `lui`/`lw` and `lui at`/`sw` pair, nothing shared; with `x[]` arrays cc1
  shares the address and the eight temporaries spill. It looks like a function compiled with plain absolute scalar addressing (the `-G0` behaviour for
  4-byte scalars, the same finding as `Frame_vsync_cb`): a `-G` decision, not a source reshuffle.
- `func_800664BC` (0x12C): **RESOLVED, MATCHING since m7-mainrule1 r2** (a one-use `u8 *rec = Stage_request;` set at the top, ruling Q2; docs/hard/hard-m7-mainrule1.md).
- `func_80067E6C` (0x18C): 87 differing lines with the `Rec16` form (the target steps pointers through the 16-byte strides of fifteen records). It is
  also the first caller of `func_800176A4` (hand-asm-like, copies 16-byte blocks) in C.
- `Card_init` (0x180) matched at the first attempt (plain gp-relative scalars): MATCHING, not listed here.

### Boot-rung FUNCTIONAL functions: `cd_loader.c` (decomp7-r1)
`func_80017B24`, `func_80019DE0` and `Sce_flag_set` are `NON_MATCHING` C; the plain `INCLUDE_ASM` stays in the `#else`. Equivalence waits for the boot-rung RAM compare (M7); `make nonmatching-check` is green with them.
- `func_80017B24` (fade rectangle: fills the TILE and links it and the DR_MODE into the OT of the current buffer): 12 differing lines at best, a register swap between two temporaries (**m7-swfix24: stale, the committed form was 61 lines in place; now 21**, docs/hard/hard-m7-swfix24.md). The permuter's best was score 140 after 6 minutes.
- `func_80019DE0` (sound start-up: fills the five SndSlot records and the two-word `SpuEnvRec`, then `SpuSetEnv`/`SsStart`): not attempted for a match.
- `Sce_flag_set` (set scene flag, then its dependent flags): 12 differing lines. The target keeps the first byte store above the compare, so the branch delay slot is not filled; the permuter's better results read an uninitialised variable. Size 576 vs 580 bytes. The form tried: `u32 n` parameter, `Sce_flag[n >> 3] |= 0x80 >> (n & 7)`.

### Stage-load FUNCTIONAL function: `func_80018BB8` (`cd_loader.c`, m7-load)
`NON_MATCHING` C with the plain `INCLUDE_ASM` in the `#else` (1624 bytes, a three-sub-state ring of 32 quads). about 115-120 differing lines at best after a
20-minute attempt (size 1612-1632 vs 1624; the committed form, with field stores for the quad set-up, is 179 lines, 1692 bytes). What was learned: the cos/sin table is one `SinCos {s16 cos, sin}` array (a separate array per half gives the
wrong `lui/addu` addressing; the relocation then names `Load_screen_ring_sincos` where the target names `D_80099ADA`, which `tools/diff.py` counts as a
difference); the inner radius of sub-states 1 and 2 must share one variable with the buffer counter of sub-state 0 (`k`), or cc1 picks other registers; the target
shares the tail `Fade_ctl_counter = n; Fade_ctl_substep++` between sub-states 0 and 1 (a `goto` into the block did not reproduce it). What is left is register
allocation of the quad pointer and the OT pointer and the tail.

### Boot-rung FUNCTIONAL functions: the loader, the sound mixer and the text/message code (decomp7-r1)
All `NON_MATCHING` C with the plain `INCLUDE_ASM` in the `#else`; equivalence waits for the boot-rung RAM compare (M7), until then `make nonmatching-check` is green.
Not attempted for a match (time box): `func_80053B40` (the message windows, 0x7BC), `Debug_draw_text` (the debug text queue, 0x450), `func_8001AEF0`
(the sound mixer step, 0x400), `func_8002E7A8` (the actor pool reset, 0x2A8), `Actor_stage_reset` (the actor record reset, 0x210),
`func_80019DE0`, `func_80017734`. Two things worth knowing for a later match: `func_80053B40` calls code through three `u32` tables (`Moji_command_handlers`,
`Moji_draw_handlers`, `Moji_frame_draw_handlers_9`) and `func_8001C95C` through `D_80087680` (the CD request states), all written with `PS1_FN`, which on the PC aborts
until the forward registration (`pc_ps1_fn`: a table mapping a PS1 code address to its native function) exists (R4); `func_8001AEF0` contains no
indirect call. The inverse operation (`pc_ps1_fn_addr`, native function to PS1 address) is a separate prerequisite, for the `func_80012F78` store
only (entry above). The first two tables of `func_80053B40` are indexed by the opcode itself from a base 0x84 entries before the table's first
handler (the code builds `Moji_command_handlers + op * 4`, so the table proper starts at 0x8008AB2C and has no symbol yet).

### Title rung, st01 FUNCTIONAL functions (decomp8-r1)
`func_80100098`, `func_801002E4`, `func_8010049C`, `func_80100920` and `func_80100A70` in `src/ovl/st01/title_screen.c` are `NON_MATCHING` C with the plain `INCLUDE_ASM` in the `#else`; equivalence waits for the M7 RAM compare. `make nonmatching-check` does not cover overlays; the working test is `make pc-check` plus a read.
- `func_8010049C` could not byte-match when its `switch` table lived in the overlay's head data (`jtbl_80100004`) while cc1 emitted its own `.rodata` table. Since m7-ovljtbl (docs/rodata.md, "Overlays") the table is the `.rodata` of the function's own object at the original address, so the blocker is gone. MATCHING since m7-swfix15 (`Title_task_rec` counted as an array element; docs/hard/hard-m7-swfix15.md).
- `func_80100920` (the three-part row sweep): 5 differing lines at best (permuter score 70 after 8 minutes); the target builds the colour word in another operand order.

### Stage rung, the pose pair (m7-stage18 r1)
`func_800329D4` and `Actor_pose_build` in `src/main/actor_anim.c` are `NON_MATCHING` C with the plain `INCLUDE_ASM` in the `#else`; both have a `pc_functest` test.
- `func_800329D4` (1,996 bytes): not attempted for a match beyond the m2c output (time box). The original is 330 straight-line instructions that unpack the two packed frames
  (12-bit fields in groups of three words) in place, so its stores overwrite words it still has to read: the halfword at 0x19C comes from the byte at 0x19C shifted left by 4,
  because the word at 0x198 had already been overwritten by the field stored at 0x19A (found with an R3000 interpreter run over the split's text on random records and frames; the C keeps the quirk and says so).
  A match would have to reproduce that order of loads and stores; the C unpacks field by field into the destination instead.
- `func_800325D4` (now `Actor_pose_build`; 1,024 bytes): best 9 differing lines (no permuter run; the task allowed it for this function). Two lines are the bone-table pointer's `lui %hi / lw %lo` against the numeric *Update (m7-lane6big1): MATCHING: the pointer read through the `[]` extern `Actor_bone_vector_table_address` and the address of the frame vector 0x120 taken after the root matrix copy; `docs/hard/hard-m7-lane6.md`.*
  `lui 0x800e / lw -0x2a00` (the word at 0x800DD600 has no symbol; a data symbol for it, with the function's `D_` name, may close them), the rest the order of the three scratchpad address
  loads against the first call's argument setup (`jal RotMatrix` delay slot). What got it that close: a `switch` for the mode (`case 0:` before `default:`, then the cases 1, 2, 3 in that order), one
  macro per scratchpad object (`POSE_MAT`, `POSE_VEC`, `POSE_SHIFT`) and the frame pointer `a` assigned after the translation stores.

### Contact_move_actor (stage rung, m7-stage19 r1)
The trigger-hit position copy (440 bytes, `src/main/collide_moji_hud.c`). The C reads the same, but a byte match is one line away: 1 differing line (permuter score 200) with the scratchpad base held in an `int` assigned after `if (r != 0)` and the first halfword read through a `volatile u16 *` (the target reads halfword 0x1F8000C0 twice, `lhu` then `lh`, off one `lui/ori` base; every plain form lets cc1 reuse the first load, and the volatile form makes the second one `lhu` instead of `lh`: the shift by 16 drops the sign extension, so the two read the same). 30 minutes of permuter on the plain base and 12 on the near-match found nothing below it (best 415 on the plain base).
It is now FUNCTIONAL (m7-stage20 r1): `NON_MATCHING` C with the plain `INCLUDE_ASM` in the `#else`, test `src/pc/functest/Contact_move_actor.c` on the production callee chain (`func_8004B3C0`, `func_8002FE74`, `func_8004B6AC` as C with `Map_cells_around_point`, `Map_tile_by_index`, `Map_cell_index` and the box tests `func_8004E304`/`E490`/`E750` through `Map_box_tests` as the game has it; nothing is replaced). `func_8004BDC8` is C now (FUNCTIONAL with its own test, m7-bdc8c r1) and runs in the chain; the test covers the result bits 0x300, 0xC00 and 0x3000 alone and combined, and `func_8004B6AC`'s call of BDC8, its nonzero result, the additions of `S+0x106/0x108/0x10A` and the shifts of nonzero corrections (the scripted stand-in is gone from `func_8004B6AC`'s test). Not exercised by the scenes: table indices 4..7, types 0x40..0x7F (the box tests `func_8004EA10`/`ECD0`/`EF90`/`F150`, FUNCTIONAL callees with their own tests). One survivor of the additions/shifts check in `func_8004B6AC`'s test is unreachable and equivalent: the `S+0x10E` -> `S+0x114` shift (B6AC clears `S+0x10E` at entry and no reachable callee writes it). Match attempt this round (about 20 minutes): the volatile first read of each of the three scratchpad halfwords and the reset path's loads in the target's order give 18 differing lines (432 bytes against 440); the second and third halfword in the target are `lui` + offset twice, here `lui/ori` once (a held pointer, tried: 20 lines). The one-line near-match of the earlier session is not reproduced.

### func_8002C794 (stage rung, m7-stage20 r1)
The queue-one-record function (312 bytes, `src/main/stage_sounds.c`, next to the FUNCTIONAL `Shadow_queue_actor`). FUNCTIONAL (`NON_MATCHING` C, plain `INCLUDE_ASM` in the `#else`), test `src/pc/functest/func_8002C794.c` on the real callee chain of the height probe (`Record_height_probe` and everything under it is C). Match attempt: 316 bytes against 312, 63 differing lines; the target keeps the count `n` and `n * 12` live across the call to `Record_height_probe` (six saved registers, frame 0x30), cc1 re-derives them from the count word and spends a different register set. Separate `extern` symbols per halfword field (as the asm names them) make the relocations agree, the allocation does not. Permuter 30 minutes (`-j3`): best score 1475, no near-match.

**m7-card-t9zm, after the `-G0` cut (`src/main/shadow.c`, `docs/compiler.md` "ninth" amendment):** still FUNCTIONAL, now measured at `-G0` with the count as a scalar and the field-array spelling that matched `func_8002CA10` (`Shadow_queue` as `u16 *` and `Shadow_queue_ground_y/04/06/08/0A[n * 6]`): 52 differing lines, 304 B against 312 (the cut makes it better, not equal: the target keeps `n * 12` in `$s0` across the probe call and recomputes the other offsets from `n` in `$a0`, cc1 keeps a single offset). Permuter, 25 minutes (`-j6`), best score 315 on an edit that moves the `Shadow_queue_ground_y[n * 6] = h;` store into the probe's branch (not equivalent: the other branch would not store the height); the score-336 form with that edit is 24 lines. Its test needs the count read through an unsized view (`Shadow_queue_count_view[]`, an asm label on the same symbol): through the `-G0` scalar gcc assumes the halfword at `A+0x16` cannot be the count word and moves the count's store above that read, which fails the test's overlap row (`A+0x16` on the count) though no actor record lies there in the game.

### `main:Shadow_queue_actor` (m7-card-t9zm, after the `-G0` cut)
`func_8002CB18`, measured with it below, is MATCHING since m7-mainrule1 r2 (`docs/hard/hard-m7-mainrule1.md`).
`Shadow_queue_actor` stays FUNCTIONAL (`NON_MATCHING` C with the plain `INCLUDE_ASM` in the `#else`; test `src/pc/functest/Shadow_queue_actor.c`) in `src/main/shadow.c` (`-G0`). Measured with the count as a plain scalar (the `func_8002CB18` figures are the historical attempts from before its match): **`Shadow_queue_actor`** (324 B) 20 differing lines, 320 B, with the same field-array spelling as `func_8002CA10` and the `+0x16` halfword read after the probe call (the target keeps `n * 12` in `$s1` and `n` in `$s2`, mine the reverse and a `sll $a0, n, 1` hoisted above the branch: the shared `n * 6` the later stores reuse). **`func_8002CB18`** (196 B): 32 differing lines, 200 B; the target walks the records with three pointers (`$s2` the record, `$s1` the record's +6 halfword, `$s0` a byte offset into `Shadow_queue_radius_bits/0A`) and loops with `slt` on a count that is live in `$s3`; every spelling tried (`rec++` with an index, a byte offset advanced by 12, do-while, declaration orders: all 24 permutations of the four locals with three initialisation orders) kept `+0x16`-style reads in `$a3` and a different order of the three `andi`s before the call. Permuter, 20 minutes each (`-j6`): `Shadow_queue_actor` best 270 (a `s8 *` temp for `arg0 + 0x76`), `func_8002CB18` best 1120. No near-match; not pursued further (time box).

### func_80027F78 (stage rung, m7-stage20 r1)
The vertex projection and ordering-table hook of a player record (932 bytes, `src/main/stage_sounds.c`, called by `func_80027678`). FUNCTIONAL (`NON_MATCHING` C with the plain `INCLUDE_ASM` in the `#else`), test `src/pc/functest/func_80027F78.c` (GTE through `include/gte.h`, the OT links through `getaddr`/`setaddr`/`catPrim`). Short match attempt only (the function is over 400 bytes, the rule is a short try): the C compiles to 896 bytes against 932 with 174 differing lines; the original is hand-scheduled (the matrix words go through `$t4`-`$t7`, the ordering-table arithmetic through `$t0`-`$t2` and `$t6`, a loop counter in `$a3`) and the C's allocation differs from the first RTPS on. Not pursued with the permuter (time box).

### func_80019C20 (stage rung, m7-stage20 r1)
**MATCHING since m7-swfix27** (`docs/hard/hard-m7-swfix27.md`: the request bytes as `u8` scalars and the table test as an if / else-if). Kept as the record of the FUNCTIONAL stage:
The per-frame music hook of the area `Stage_request_stage` (248 bytes, `src/main/cd_loader.c`, a sibling of `Music_start_area_sequence`). FUNCTIONAL (`NON_MATCHING` C with the plain `INCLUDE_ASM` in the `#else`; the stage table is read through `| PS1_KSEG0_BASE`, which the original does not have: a stage with no table (0) reads low RAM on the console, and `PS1_P` of 0 aborts on the PC), test `src/pc/functest/func_80019C20.c` (the hook entries are the game's own `func_8001D854` through an installed R4 table; a hook that changes `Stage_request_stage` and the game's other, asm, hooks are not reached). Match attempt: the plain C is 264 bytes against 248 (35 differing lines; the first version without `need` and a restructured one 33): cc1 keeps the flag in `$s0` and saves `$s1` where the original keeps it in `$a1`, nothing live across the second call. Permuter 30 minutes (`-j3`): best score 590, reached only by testing the uninitialised `need` and `table` before the hook call (not a semantics-preserving form), so no match.

### func_80027BE0 (stage rung, m7-stage21 r1)
The triangle queue of a player part's mesh (436 bytes, `src/main/stage_sounds.c`, called by `func_8002786C`). FUNCTIONAL (`NON_MATCHING` C with the plain `INCLUDE_ASM` in the `#else`), test `src/pc/functest/func_80027BE0.c` (shared model and driver: `meshtest.h`). Match attempt: 396 bytes against 436 (70 differing lines): the original keeps the loop's constants (the scratchpad words, the index-word masks, the stride) in `$t5..$t9` and bumps three pointers by the stride; cc1 re-derives them per iteration. Not run through the permuter (the GTE macros are single instructions with their operands in C variables; the register choices cannot be steered). Worth knowing for a later match: the first record's RTPT runs before the count is looked at (a mesh with no triangles and list address 0 reads low RAM; the C ORs in the KSEG0 base so the read translates on the PC).

### func_80027D94 (stage rung, m7-stage21 r1)
The quad queue of a player part's mesh (484 bytes, `src/main/stage_sounds.c`, called by `func_8002786C`, sibling of `func_80027BE0`). FUNCTIONAL (`NON_MATCHING` C with the plain `INCLUDE_ASM` in the `#else`), test `src/pc/functest/func_80027D94.c` (shared model and driver: `meshtest.h`; the fourth vertex goes through RTPS and the depth is AVSZ4). Match attempt: 460 bytes against 484 (67 differing lines), the same cause as `func_80027BE0` (loop constants in `$t5..$t9`, three pointers bumped by the stride); not run through the permuter for the same reason. A record's vertex-index word holds a fourth index in byte 3 only for quads.

### func_8002786C (stage rung, m7-stage21 r1)
The player parts drawer (884 bytes, `src/main/stage_sounds.c`; it calls `func_80027BE0` and `func_80027D94`, both C since the two commits before). FUNCTIONAL (`NON_MATCHING` C with the plain `INCLUDE_ASM` in the `#else`), test `src/pc/functest/func_8002786C.c` (the real callees run, shared model and driver `meshtest.h`).
- `func_8002786C`: two structures tried for a match, 1,064 bytes against 884 (202 differing lines) with the matrix words and the halfwords addressed by raw offsets; the cleaner form that is committed is 832 bytes
  (210 differing lines). The original is the Psy-Q matrix macros expanded inline: every word and halfword load goes through `$a3` and the temporaries `$t4..$t6`, the scratchpad bases are rebuilt with `lui/ori` before
  each group of loads, and the part index is loaded again from the table before each of the three columns and the vector. The project's `gte.h` macros are single instructions with their operands in C variables, so
  the register choices cannot be steered; no permuter run (it does not take the GTE macros).

### func_8004AF28 (stage rung, m7-stage21 r1)
The collision probe of a point (696 bytes, `src/main/collide_moji_hud.c`, called by `Actor_action_step`). FUNCTIONAL (`NON_MATCHING` C with the plain `INCLUDE_ASM` in the `#else`), test `src/pc/functest/func_8004AF28.c` on the production chain (`Map_cells_around_point`, `Map_tile_by_index`, `Map_cell_index`, the box tests `func_8004E304`/`E490`/`E750` through `Map_box_tests`, `func_8004A060`).
- Match attempts: the walk as written (tile as `s32`) is 73 differing lines at 700 against 696 bytes (`diff.py --nonmatching`); a `s16 tile` variant was worse (76 lines), reverted. The register use of the original (the part walk in `s0/s2/s3` with the box pair in `s1/s4`, the point's cell loaded twice) is not what the structured walk gives; no permuter run (the function has two nested do-while loops with calls through a table, past the 45-minute box).
- Mutation controls: 42 hand mutants of the C, 35 caught in r1 and 36 since r2: the record height `org[1]` dropped from the part heights (r1 called it equivalent) is caught by the signed-height-wrap fixtures (grid origin (62,62), point (0,0,0), cell 17, record origin (0,32767,0), one box x/z -5..5, one part y0 = 0, y1 = 20, type 8, flag 0x4000: record height 0 returns 1 / marker 1, 32747 (a3 = 32767, no wrap) returns 1, 32748 and 32767 (a3 wraps) return 0 / marker 0, -32768 with y -20..0 returns 0; the halfword sums wrap and `func_8004A060` reads them signed) and by random heights at the ends of the signed halfword. Survivors, with their actual bounds: the flat-floor return of 0 and its three conditions (the point's own cell is listed first by `Map_cells_around_point`, so it is walked last and returning 0 there equals walking off the end; only the model-equals-C comparison covers the flat path) and a `0x30` mask of the box-test index (the random scenes use types 0x00..0x3F, the fixtures 0x08, 0x0C, 0x0D, and that test registers only the box tests 0..3; a type of 0x40 or more would index `func_8004EA10`/`ECD0`/`EF90`/`F150`, which are FUNCTIONAL C with their own tests but are not in this test's table; `func_8004920C`'s r3 test shows they can be registered). The random domain is bounded: positions within +-0x3F0 on a 16 x 16 grid whose origin is 61..63, records within 20 of the point, boxes of extent 8..30, heights within 100 of 0 or of an end of the halfword.

### func_8004920C (play path, m7-userpath21 r1)
The ground-height probe under a point (572 bytes, `src/main/collide_moji_hud.c`, called by `StgFx_init_effect`): the flat-floor height of a negative tile, else the lowest box-list part top that lies above the probe point's bottom. FUNCTIONAL (`NON_MATCHING` C with the plain `INCLUDE_ASM` in the `#else`), test `src/pc/functest/func_8004920C.c` (the production chain: `Map_cell_tile`, the box tests `func_8004E304`/`E490`/`E750`/`EA10`/`ECD0`/`EF90`/`F150` (indices 0..7 of `Map_box_tests`, all C) through the table, `func_8004A060`; 40 fixture rows with literal results and literal whole-RAM and whole-scratchpad images, an asm-order model, 4,000 random scenes, the argument at an aligned place and overlapping the copy's destination at S+0xBC; an odd address would fault the original's halfword loads and is not run). r2: every run snapshots, compares and restores all of RAM and the scratchpad on a position-dependent pattern base (`fullmem.h`); 1,080 far-store controls (RAM +0x1F0010, scratchpad +0x1F00) are all rejected; 7 explicit flawed asm-order models are each rejected 3 times or more. r3: the existing C box tests 4..7 are registered in the private R4 table; 11 new rows (a passing and a rejected point each for 0x40, 0x50, 0x60, 0x70, and the modes 0x45 / 0x55) carry hand-derived trimmed boxes at `S+0xF0..0xFC`, and the generator draws first-part types `0x00..0x7F` (box tests accepted / tested by nibble 4..7: 143/249, 128/254, 211/274, 182/223); 12,262 checks. Limits: the callees run for real, so their reads outside the scene are not logged; types `0x80` or more (table entries 8..15, empty in the scene) are not generated; the modes `0x45` / `0x55` of `EA10` / `ECD0` flip the sign of the cell offsets `S+0x124..0x12A`, which this function clears first, so the flip is exercised but not observable.
- Match attempts (about 70 min, permuter 15 min): the walk as written is the structure of the asm, but cc1 turns the second induction variable `lst = ent + 8` into an offset of `ent` (the two pointers merge into one register where the original keeps both, `s3`/`s5` against `s4`), and an extra register `s6` appears for the part pointer; the `u16 *` typed variant gives the same score (2305), the permuter's best (740 of 960) used a throwaway `lst = ent + 8;` inside the inner loop, which is not a source form the original can have had.
- Mutation controls (r1): 24 hand mutants of the C, 22 stopped (the tile test `<= 0` to `< 0`, a wrong `~`, mask or shift of the flat-floor height, the list swap, the flags mask 0xFFF to 0x7FF (a fixture and bit-wise random flags catch it), the best's start, `<` to `<=` on the bottom test, a missing clear of S+0x124 or S+0x12C, the box halfwords' record origins, a single part, the part heights, a stray scratchpad store, the second source word loaded after the first store, the unmasked record word, a wrong part type or count field; five of them stop with a crash, not a failed check: `tile < 0`, the box z halfword from the x origin, the unmasked record word, the type read at +6, the count at +8). The two left are equivalent: `<=` for `<` on `box[4] < best` (an equal value replaces the best with itself), the box-test index mask 0x70 for 0xF0 (it differs only for a type of 0x80 or more, past the 8-entry table).
- Mutation controls (r2, one at a time under `ulimit -t 150` / `-v 6000000`, on the whole-image test): 14 further mutants, 13 killed (two by crash: `tile < 0`, the box z origin from x; also stray stores at scratchpad +0x1F00, RAM +0x1F0010, an extra store at S+0x128, the second source word loaded after the first store, the flags mask 0x7FF, `<=` on the bottom test, the part height field, the best's start 0x7FFE, a capped part count, the list slot), the one left was the box-test index mask 0x30 for 0xF0, which survived only because the test registered no box test above index 3 (not an equivalence).
- Mutation controls (r3, same caps): with box tests 4..7 registered the 0x30 mask is killed (669 failed checks; the reviewer's case: map origin (62,62), point (0,0,0), tile 1, one box [-5,5], one type-0x40 part leaves `S+0xF8` = 4, the mutant 5), as are the masks 0xE0, 0xB0, 0xD0, 0x50, 0xA0, and `tile < 0` (crash), the flat shift, flags 0x7FF, `<=` on the bottom test, best 0x7FFE, a missing clear of S+0x128, the part height, the box z origin, a capped part count (crash), stray stores at scratchpad +0x1F00 and S+0x128: 17 of 18 killed. The survivor, mask 0x70 for 0xF0, differs only for a type of 0x80 or more (table entries 8..15), which the scene does not hold and the generator does not produce: a bound of the fixture domain, not an equivalence.

### func_800441CC (play path, m7-userpath21 r1/r2)
The per-step handler of the stage effect record that `StgFx_init_effect` sets up (592 bytes, `src/main/stage_fx.c`): runs the record's handler `D_8008A214[+9]`, then by the kind `+0xE` and the flags `+3` starts a near-object effect (`Nearobj_append_single`) at the record's position `+0x38`, or, for flags 6 with `+0xF` nonzero, only adds to the word `D_800B5338` when the player is within half the halfword `+0x3E`. FUNCTIONAL (`NON_MATCHING` C with the plain `INCLUDE_ASM` in the `#else`), test `src/pc/functest/func_800441CC.c` (recording doubles for `Nearobj_append_single` and the three handlers behind a private R4 table; 43 literal rows with literal call lists, callee-input snapshots and whole-RAM and whole-scratchpad results, 6,000 random cases, the record placed over the player position, `D_800B5338`, `D_800B5224` and the callee's inputs). r2: each double logs a snapshot of everything the production `Nearobj_append_single` reads (the 8 bytes at `a`, the word at `f+4`, `Nearobj_count`, `Nearobj_slot_mask`, the 24 pointers `Nearobj_slot_records`) or of the 0x48-byte record a handler gets, with valid seeds for the conditional reads. r3: at every baseline effect entry the selected pointers (the mask's bits, 6,153 entries with one, 37,048 pointers) are asserted word-aligned, KSEG0 and with the whole object `+0xBC..+0xC3` inside RAM (random pointers are word indices over the RAM range, scaled; the handler's scripted store that hits a selected pointer drops its bit, 4 times; the validator has its own negative controls, and the old formula (offsets up to 0x4BFFFC) fails 11,753 checks); 8,992 change-then-restore controls (every snapshot byte of every call, in the rows and 40 random cases) must each change the log; 1,586 far-store controls are all rejected; 8 flawed asm-order models are each rejected 13 times or more.
- Match attempt (about 2 hours, permuter 20 + 15 min): the best at the right size (592 bytes) has 23 differing lines (score 405): four explicit call sites that differ only by their constants (cross-jumping then shares the tail as the original does), an extra `case 1:` merged with `default:` in the inner switch to get the `slti` range check, the parameter cast by a macro (a second variable aliasing it costs a callee-saved register). What does not match: the first statement of the add path is a read-modify-write of `D_800B5338` as a non-gp scalar (`lw`/`sw` of the symbol with `lui`), but at `-G32` cc1/maspsx make a scalar extern of that size gp-relative, and the array declaration (`la` + `lw 0()`) is a different shape; `-G0` alone does not make it match either (60+ differing lines either way in the r1 review), so the `-G0` reading is a hypothesis, not a finding: a per-file `-G0` amendment of D1 for a split `stage_fx.c` is a decision gate, not taken, and the products' register allocation in the distance test also differs.
- Mutation controls (r1): 34 hand mutants of the C, 33 caught (the handler index, the colour index, every shape constant, the 0x40 flag mask, flags 6 against 7, the `+0xF` test, the radius halving (no halving and an arithmetic shift), each argument of the effect, each axis of the distance, `>=` against `>`, a signed compare, the `D_800B5224` test and its signedness, the amounts for `+0xF` of 2, 3 and others, the low-24 mask, the `0x01000000` or, the other-kind early return, a stray store, reading the colour byte before the handler); the one left is equivalent: the top-byte mask `0xFE000000` for `0xFF000000` (bit 24 is set by the final `| 0x01000000` anyway). r2: 26 mutants (the r1 kinds plus the snapshot-visible ones: the effect's `h`/`i`/`g`/`a`/`f` arguments, the kind-default fall-through, a stray store on the record, at RAM +0x1F0010 and on `D_800B5338[1]`), all killed one at a time.

### func_8004441C (play path, m7-userpath21 r1/r2)
The per-frame step of the stage fade-effect record that `func_800441CC` runs beside (1,296 bytes, `src/main/stage_fx.c`, handler of the table `StgFx_growing_model_handlers`): the counter `+0x44` grows by `+0x46`, the scale `+0x3E` by the counter; by the kind `+3 & 0xF` (1, 2, 4, 5, 6 and a default for the rest) each derives a grey level (the colour word `+0x40`, under the code 2) from the scale and three 8-byte-entry tables (`Stage_fade_end_scale`, `Stage_fade_scale_bound_kind1`, `Stage_fade_scale_bound_kind2`) or ends the effect (`+0x3E` zero, the stage byte `+8` up), and all but the end turn the scale matrix at `+0x18` about Y (`RotMatrixY`, counter `+0xB`). Over 1,000 bytes: FUNCTIONAL-first (`NON_MATCHING` C with the plain `INCLUDE_ASM` in the `#else`, no match attempt), test `src/pc/functest/func_8004441C.c` (`RotMatrixY` runs for real, with the sine table the test writes; 64 literal rows with literal results and full images (the last seven with quarter-turn matrices), 6,000 random cases including records over the tables). r2: whole RAM and scratchpad on a pattern base, 1,628 far-store controls all rejected, 8 flawed asm-order models each rejected 3 times or more.
- Not run: a zero divisor in the default kind (the original's `break 7` trap; the generator drops those cases). The `break 6` (divisor -1, dividend 0x80000000) cannot occur: the dividend is a 16-bit difference shifted by 7.
- Mutation controls: 60 hand mutants of the C, 54 caught (three by crash); the six left are equivalent: the initial words `+0x18` and `+0x28` (their low halves are overwritten right after), the counter's angle not wrapped to a byte (the sine wraps by 0x1000), the dead clamp `a >= 0x100` of kind 1 (the level never exceeds 0x60 there), `<=` for `<` at `0x80` in kind 2 and at `0x400` in kind 4 (the level is the same either side).
- Mutation controls (r2, whole-image test): 17 mutants run one at a time, 14 killed (one by crash: a store at +0x1F0010 of the record); the three left are equivalent: the dead clamp `a2 >= 0x100` of kind 1, `<` for `<=` at `0x80` in kind 2, `a2 <= 0` for `== 0` in kind 6 (the level is never negative there).

### Actor_action_step (stage rung, m7-stage21 r1)
The per-frame step of an actor record (660 bytes, `src/main/actor_actions.c`, between `Actor_mode_init` and `Actor_action_stand`). FUNCTIONAL (`NON_MATCHING` C with the plain `INCLUDE_ASM` in the `#else`), test `src/pc/functest/Actor_action_step.c` on the production chain (`func_8004AF28`, `Contact_move_actor` and its callees, `Actor_anim_request`, `func_80051BAC`).
- Match attempt (one build): the record accessed at raw byte offsets with `memcpy` for the two position copies is 28 differing lines at 696 against 660 bytes (`diff.py --nonmatching`): the original copies with `lwl`/`lwr` pairs and four word moves in the asm's order and keeps `$s0` as the record; the C calls the library `memcpy`-sized expansions differently. No permuter run (the box was spent on the test and the callees).
- What the test does not run: the three direct callees `Player_hit_react`, `Weapon_dispatch_special`, `Weapon_dispatch_normal` are the closure's stubs (`Weapon_dispatch_normal` has been matched C since m7-userpath23 r1, so its stub no longer applies in the production build; this test's child process still stubs it) in a child process with `MML_PC_MISSING=log` (only the set reached, each in the row where it is first reached, is compared; the stubs return 0 without effect, so their effects are not covered) and the asm handlers of the two tables: the before table `D_80089FF8` has C at entries 5, 7, 8 (`func_800400B8`), 9, 10, 12, 15..20 (these run for real in the production-table rows and in half of the random cases), the 9 others (0..4, 6, 11, 13, 14) and all 21 of the after table `D_80089FA4` are asm and are bound to labelled stand-ins that only log which entry the read selected (`x<i>` / `y<i>`): what the 30 asm handlers do is not covered. The older rows replace all 42 entries with two recorders each (even and odd entry), kept as supplemental dispatch coverage (the second read of R+9 after a changing action, which no production handler provides): they say nothing about production handlers. Every literal row compares the whole record, the scratchpad window 0x30..0x13F, the counter window around `Actor_effect_counts_by_class` (the 16 stale counters, seeded 0xA0 + k, and 0x20 bytes either side) and the list buffer with a complete expected image, with a collateral-store control (the counters are zero after a row that reaches `func_80037440`, plus one in counter 0 per live slot of class 0x80, else as seeded; the pool, the mode 0 and its selector byte are built explicitly by every setup: an empty pool, or the row's live slots). Since m7-stage22 r1 the three helpers of `func_800400B8` (`func_80040818`, `func_80040710`, `Actor_try_weapon_request`, and behind the last `func_80040E00`, `func_80040E9C`, `func_800423DC`, `func_80042458`, `func_80037440`, `Actor_anim_request`) are production C: 18 PRODUCTION rows of action 7 and 8 (two of them the floor-raise sound rows, two the live-slot rows of the `func_80037440` gate) pin their effects through `func_800400B8` with complete literal images derived by hand (`func_80040710`'s answers 1 (two ways) and 0, `Actor_try_weapon_request`'s four accepts and the refusals, the `+0x174` / `+0x178` / `+0x104` stores of `func_80040E9C`, the `func_80037440` gate through `Actor_effect_limits[0]`, the zero row of `Weapon_attack_rows`), and 5,000 random cases (a vector block behind R+0x78 for `func_80040818`, the fields `Actor_try_weapon_request` reads biased; counted: 684 reach `Actor_try_weapon_request`, 82 accept, 84 get `func_80040710`'s answer 1). Not covered: `func_80040818`'s success path (a wall scene, its own test `src/pc/functest/func_80040818.c` pins it; the rows use its two early answers 0 and the random cases never reach it), so a `func_800400B8` that dropped the call or ignored the answer 1 is not caught here.
- Mutation controls: 43 hand mutants of the C, 41 caught; the two left are equivalent: `func_8004AF28` on R+0x2C instead of R+0x14 (the copy just made the two 8-byte areas equal) and `r >= 0` for `r > 0` (the `r == 0` case has left the chain before).
- Mutation controls of the production rows (m7-stage22 r1): 28 hand mutants of `func_800400B8`, `func_80040710` and `Actor_try_weapon_request`, 27 caught; the one left (`func_800400B8` without its `func_80040818` call) is the uncovered success path above.

### func_80040818, Actor_try_weapon_request, func_80037440, func_800497CC and the matched helpers (stage rung, m7-stage22 r1)
The stop at pass 7340 of the scripted run (`--press cd:9+400 START --press cd:9+700 CROSS`) was `func_80040818` (the first helper of `func_800400B8`); the run now stops at `Actor_action_jump` (552 bytes, the after table's entry 7), same pass.
- `func_80040818` (724 bytes, ledge step; `src/main/actor_actions.c`): FUNCTIONAL, test `src/pc/functest/func_80040818.c` (12,413 checks; the scratchpad window 0x30..0x13F is part of every fixture row's literal image, built from the initial window and the row's own data with no production callee and no model run: the last probe's point, the vector words and, from a hand-derived per-row table (`sc_lit`), the cell list at 0x118, the trimmed box at 0xF0..0xFC and the marker at 0xFE; every other byte unchanged), 61 hand mutants of the C, all caught but two equivalent: the logical shift of the direction and the second read of the height; three shared-callee scratchpad stores outside the point and vector ranges (an extra store to 0x130 in `Map_probe_floor`, to the stale list slot in `Map_cells_around_point`, a wrong 0xFC in `func_8004E304`) pass the r2 test and fail 54, 54 and 47 checks of this one). Match attempt (45 min): 83 differing lines at 756 against 724 bytes (the compiler orders the two probe points' stores and keeps the vector pointer in a register where the asm reloads it).
- `func_800497CC` (wall probe; `src/main/collide_moji_hud.c`): FUNCTIONAL, test `src/pc/functest/func_800497CC.c` (16,737 checks, 28 of 30 hand mutants caught, the two left equivalent or unreachable: tile 0). Its caller `func_8004976C` is MATCHING.
- `Actor_try_weapon_request` (664 bytes; the request step of an actor record): FUNCTIONAL, test `src/pc/functest/Actor_try_weapon_request.c` (40,233 checks, the real `func_80040E00` / `func_80040E9C` / `func_80037440` chain, 48 literal rows each also through an independent asm model, 6 model-only controls, 20,000 random cases; 66 hand mutants, 65 caught, the one left equivalent: clearing `+0x176` after the `func_80040E00` call instead of before, which nothing in that chain reads). Nearest build: 29 differing lines, 660 against 664 bytes (frame 0x30 against 0x28, the argument copied a1 -> a2 -> s2 in the asm, the two row loads swap registers); a 25-minute permuter run (`-j2`) did not close it (best candidate 15 differing lines, frame still 0x30, with a dummy assignment inside a condition: not adopted). Two quirks found on the way (they matter for the matched helpers): `(a3 << 16) == 0` compiles to `sll v0,a3,16` where `& 0xFFFF` gives `andi`; storing 0x86 / 0x82 through `*(s8 *)(rec + 0x174)` gives the `li v0,-0x7a` / `-0x7e` of the target; the two accept conditions joined with `||` in one `if` put the shared accept block after (b) as the target has it.
- `func_80037440` (244 bytes; counts the live slots by id against a limit table): FUNCTIONAL, test `src/pc/functest/func_80037440.c` (40,168 checks, 33 hand mutants, 32 caught, the one left equivalent: clamping the selector at 3 instead of from 4 up). Nearest build 14 differing lines of 61, 240 against 244 bytes: `Actor_effect_counts_by_class` is read both as four `$gp`-relative words and as a byte array, which one declaration cannot give; a 15-minute permuter run did not close it. The counter byte wrap (0xFF + 1) is unreachable for the counters 0..15 (zeroed first, 16 slots) but reachable for the negative ids (a class byte below 0x80, whose counter byte in front of `Actor_effect_counts_by_class` is not zeroed): two literal fixture rows (`cnt[-1]` and `cnt[-128]` preset 0xFF) and 1/8 of the random cases cover it. The whole limit-table window (-0x900 .. +0x200 around `Actor_effect_limits`) is initialized and restored.
- Matched on the way (C, byte-identical): `func_8004976C`, `func_80040710`, `func_800423DC`, `func_80040E00`, `func_80040E9C`; the last two also have native tests (`func_80040E00.c` 40,156 checks, 23 mutants all caught; `func_80040E9C.c` 20,105 checks, 33 mutants, 32 caught, the one left equivalent: the selector as `u16`; selectors 4 and 6 store 0x86 / 0x45, whose bit 2 is set, so they never restart the animation).

### Pool_defer_classC0_free and func_80031A4C (stage rung, m7-stage21 r1)
The pool-free pair (88 bytes each, `src/main/stage_sounds.c`: slot n = (arg - pool) / 0x24 resp. 0x50, the bit `0x80000000 >> n` ORed into the free word, ANDed with the other mask word, the slot's first byte cleared). FUNCTIONAL (`#ifdef NON_MATCHING`), tests `src/pc/functest/Pool_defer_classC0_free.c`, `func_80031A4C.c`. No permuter run: the difference is not statement order but the addressing of the four mask words, which the asm reaches with `lui`/`lw` and `lui at`/`sw` at every access (three accesses, three `lui`). With scalar `extern u32` this `-G32` unit compiles `$gp`-relative (72 bytes); an incomplete or sized extern array (`Pool_classC0_pending[]`, `[16]`, or a 0x40-byte struct member) is absolute, but cc1 shares the address in one register for the three accesses (84 bytes, 14 differing lines, score 570); `volatile` gives 92 bytes (score 1390); a block-scope scalar `extern` is `$gp` again. The two words `Pool_classC0_in_use`/`Pool_classE0_in_use` are also scalars at file scope in the same file (conflicting types if redeclared, an `__asm__("name")` alias worked but did not change the shape). The shape probably needs a `-G0` compile (like `cd_loader.c`) or a different original declaration.

## Read/store ordering audit (ptrorder r1): accepted cases and pattern T

Moved to `docs/hard-ptrorder.md` (the whole section, unchanged: the ordering audit, the play-path and userpath logs, the card-task entries).

## m7-userpath51 (decomp lane, r1): past the second door, and the -G0 block of Stage_choice_setup

- **The second door's transition, phase 1 and the object behind it.** The same recipe as userpath50 (`door2b.sh`: the SHORT prefix, the teleport to (-256, -1, -5420) heading 2048 at call 6000 of `Game_play_state`, `--press pass:9000 CIRCLE,8`) now walks the scene record `D_800C4C48` through phase 0 (`Scene_door_phase0`) and **phase 1, `Scene_door_phase1`** (828 B, 14 steps on the record's byte +5: steps 0 and 8 place the player at the saved position the request record `Stage_request` names, 1 / 9 raise scene flag 0x7B1, 2 / 10 wait for flag 0x7B2 and advance the player's byte +9, 3 / 11 run **`func_80048A9C`** (328 B, the fade wait: the player's flag byte +0xBD bit 0x20 is set through `((PL_WORK *)D_800B51B0)->fBD |= 0x20`, which is the form the named-field lint accepts and the compiler turns into the original's `lbu`/`ori`/`sb`), 4 / 12 clear 0x7B1, 5-7 drive the request's mode 1, 2, 3 with byte +0x19 = 10, byte +0x18 = 2, 13 ends with flag 0x7B3 and `rec[4] + 1`). Both MATCHING (`Scene_door_phase1` after the half-word scheduling of `D_800C0F96` was written as a `u16 *p` with a `u8 t` temp: the original reads the halfword once, tests it twice). `config/shift_acknowledged.us.yaml` lowered where the sites turned into references.
- **The stops behind them, in order (each an overlay function of st00: the door object's actor wrapper and its state handler):** `st00:func_801068A8` (204 B, MATCHING: the actor wrapper that copies the motion block and calls the handler row `D_8011C020[f03]`), `st00:func_80106B10` (1080 B, **FUNCTIONAL-first**: the state handler of the interactive object, a jump table over the state byte +8, 11 entries in the overlay's head data `jtbl_801000D4`, which a C `switch` cannot reuse; functest `st00_func_80106B10.c`: 138,153 checks, 6,000 seeded cases with pokes, 31 literal rows, 16 flawed models rejected, 32 mutants of the C: 31 killed, 1 equivalent (the `(s8)` cast on `StgRec.f0C`, already `s8`)), `st00:func_80106974` (412 B, MATCHING: the object's set-up; three casts: `lh` of the box word, the `lhu` sums of the position copy; the box and copy views based on the enclosing record) and `st00:func_801074F0` (224 B, MATCHING: the rotated offset; the three coordinates are `s16` parameters, the locals are declared `v`, `r`, `m` (the stack order) and the identity matrix is built with word stores as in st02's `func_80103D8C`; the permuter's best result pointed at the parameter types, which were the whole difference). The six functions of the task are used (80048704, 80048A9C, 801068A8, 80106B10, 80106974, 801074F0).
- **Where the player is after each commit** (`F6=` lines of `pc_game.log` are periodic samples of the walk before the stop, not the state at the stop; the state at a stop is read with gdb at the SIGABRT of `MML_PC_MISSING=abort`, `STOP` line of `gdbtrigstop.sh`: stage, entry byte, player, the scene record's bytes 0, 1, 4, 5, the request's mode): the stops `func_80048A9C` .. `st00:func_80106974` and `st00:func_801074F0` were reached with the player at the door (-256, -1, -5056, stage window 0x13) on the periodic samples; **at the stop `st00:func_801073A4` (and at the next one, `st00:Stg_init_flagged_ruin_object`) the state is stage 0, entry 2, window 0x13, player (-256, -2, 6208) heading 2048, the scene record (active 1, mode 0, phase 1, step 9), the request mode 0**: the load of the destination has completed (phase 1's step 8 placed the player at the request's destination) and the transition and the object set-up have not (userpath51 r1 review, finding 2).
- **Not reached:** the area behind the door as a running scene. With `func_801073A4` (76 B, MATCHING since the Addendum 4) the handler's states 1 and 7 run; the run then stops at `st00:func_80115E70` (60 B, MATCHING: the dispatch `D_8011CD2C[f08]`, reached from main's object dispatcher `Actor_step_pool_E0`) and next at **`st00:Stg_init_flagged_ruin_object` (808 B asm, MATCHING-first)**, player and scene bytes as above. The 20,000-frame bound is not reached yet; what the player does after the door cannot be assessed until these stops are converted.
- **The -G0 block of `Stage_choice_setup` (Addendum 2, user 2026-10-18).** `Stage_choice_setup` alone is the `-G0` file `src/main/stage_choice_setup.c` (D1 amendment 2026-10-18, eighth, `docs/compiler.md`); `camera.c` ends before it and `stage_record_level.c` carries the rest. At `-G0` the asm differs in 82 lines against 86 at `-G32`; the C then took `u32 i` and the `switch`; the first version used scalar externs for the request bytes and the counters, which conflicts with `scene.h`'s `s32 Game_project_total_5[], Game_project_total_4[], Stage_downtown_setup_request[]` (review finding 1 of userpath51 r1): the file now includes `scene.h` and takes the byte and unsigned views at the accesses (`*(u8 *)Stage_downtown_setup_request`, `*((u8 *)Stage_downtown_setup_request + 1)` /* PS1-layout */, `(u32)Game_project_total_5[0] / 150`); the cost is one more difference: the compiler shares the address of the request bytes between the test and the clearing store, where the original loads it again (`lui`), so 43 lines differ instead of 30, `u32 i` (the loop's `sltiu`) and a `switch` for the answer of `func_8003B360` with `default` first (the original's compare chain is `beq 1`, `slti 2`, `slti 4`; any `if` chain or case order folds the pair into one `sltiu` or a `blez`). **Result: still FUNCTIONAL** (45 minutes by hand and a 25-minute permuter run with the scalar version, base score 1350 to 1110; with the canonical declarations 43 lines): the lines differ from the original, in two groups: the compare chain (`beq 1`, `slti 2`, `slti 4`; every `if` form folds the pair into one `sltiu`, the `switch` leaves a `blez` where the original has `slti 2` / `bnez`) and the permuted registers of the loop's pointer, counter and offset (s2, s3, s4); the functest `Stage_choice_setup.c` (2,075 checks) passes with the new C and stays the check. Next idea if someone returns to it: the original may have taken the answer through a different type (the `slti` pair of a signed halfword or byte) or an inline helper.
- **`D_800C3570` (pre-existing split, not extended).** `D_800C3570` is a `u8` scalar in the `-G0` file `game_states.c` and `u8 D_800C3570[]` in `memcard_save.c` and `game_envelope.c`; `collide_moji_hud.c` declares neither: step 5 of `Scene_door_phase1` stores through the request bytes already declared (`*(u8 *)(D_800C356C + 4) = 2; /* PS1-layout: request byte +0x18 */`), which keeps MATCH (userpath50 r2 review, finding 2). `func_801068A8` is defined as `void (ObjHdr *)` because `D_8011A4A4` reaches it through `ObjCall` (review finding 1); tablecheck by identity vs `d04f81d7` adds no finding.
- **Addendum 4 (stops):** `st00:func_801073A4` (76 B, MATCHING; the reviewer's 332 B is not the size of this function; a redundant `if (obj->f0C) return 0; else return 0;` after the answer keeps the block order and was found with the permuter) and `st00:func_80115E70` (60 B, MATCHING; defined as `void (ObjHdr *)` because `D_8011A6CC` reaches it through `ObjCall`; its table `D_8011CD2C` holds `StgRec *` handlers, so the three C handlers `Stg_advance_record_state_b`, `Stg_advance_record_state_c`, `func_80116A7C` took `StgRec *` too and tablecheck by identity adds no finding). `func_80106B10`'s test now calls the C `func_801073A4` through the double `FTG_DR` (138,153 checks as before).
- **Next:** `st00:Stg_init_flagged_ruin_object` (808 B), then `func_801073F0` (152 B, the handler's state 2), the handler's states 3 and 7 (`func_8005C150`, `Player_post_request`); the area change itself is the target.

## m7-userpath52 (decomp lane, r1): into the area behind the second door

- **The stops, in order (the second-door route `door2c.sh`: the SHORT prefix, the teleport to (-256, -1, -5420) heading 2048 at call 6000 of `Game_play_state`, `--press pass:9000 CIRCLE,8`).** The run enters the destination and the object loop walks the objects of that area. Six functions of st00 (`src/ovl/st00/ruin_objects.c`), all **MATCHING**: `func_80115EAC` (808 B; the init of an actor slot: flags |= 6, the key byte at +3 decides the events 0x608 / 0x609 (a set event frees the record with `func_80031A4C`), the entry lookup `Table_lookup_entry_stage` with a key on the stack, colour word and model pointer `D_8011CD14` / `D_8011CD20`, the matrix, the 16- and 25-entry tables `D_8012256C` / `D_801225EC` copied from the model for key 0x81, the IDX tile for keys with bits 0x4F), then the stops of the object loop in order: `func_80115480`, `func_801155A4`, `func_801156C8` (292, 292 and 384 B: opcode handlers of `func_80114504`, siblings of `func_8011466C`; the third has three states with a 0x3C-pass wait kept in the halfword at entry +0xC), `func_801161D4` (724 B, the per-pass handler of a breakable object) and `func_80116750` (696 B, the per-pass handler of the key 0xA0 slot).
- **Facts that gave the matches.** `func_80115EAC`: `key` is one stack word, the entry key *and* the loop counter of both table loops (its address is passed to `Table_lookup_entry_stage`); the model's pointers are read as PS1 addresses (`PS1_P(u32, ...)`); the 8-byte table copy is a byte-aligned `Eight` (`lwl`/`lwr` pairs); the four zero stores to `D_80122620` are one `StgCell` (16 bytes) indexed by `f03 & 1`; `D_8012256C` became `u8 []` so that later users can read it by four symbols (`D_8012256C/6E/70/72`, as the original does). `func_801161D4`: the selection word `D_800B5334` (the player record's `PL_WORK.f184`, no extern of its own) is reached through a pointer local assigned just before use (`sel`); the damage mask is written `0x00FFFFFF` (the PC lint's `otmask` reads `0xFFFFFF` as an OT link; the same spelling as st09, st0e). `func_80116750`: the permuter (30 min, 156,000 iterations) found an inlined OR helper that gives the index/colour words their registers (`or_word`, `static inline`); then by hand: the second loop reuses `key` as its counter (fixed an s1/s2 swap), `index_flag = 0x10000` is set between `key = 0` and the source pointer, `entry_src++` at the end of the loop, the palette read as `*palette++`, and an unused `s32 pad[4]` gives the original's 0x10 larger frame.
- **State at the stop.** gdb `STOP` line of `gdbtrigstop.sh` at the new stop `main:Model_table_entry_set` (96 B, `src/main/model_tables.c`, called from `func_80116750+0x14c`, in turn from `Actor_step_pool_E0` / `func_80015DB4`): `stage=0 entry=2 pos(-256,-2,6208) rot=2048 scene=(1,0,1,10) reqmode=0`. The intermediate stops (`func_80115480` ... `func_80116750`) were reached on the same run and not re-measured with gdb one by one; userpath51 recorded the same position for the first of them (`func_80115EAC`).
- **Item 4 (the area behind the door):** not reached as a running scene. With no input the run stops at `main:Model_table_entry_set` before the 20,000-frame bound; UP / CIRCLE presses after pass 9300 cannot be reached because the stop comes first (the same situation as userpath51). Not assessed.
- **Variants and pokes at the tip:** all 18 variants reach their frame limit (40,000; START-L2L1-DOWN and START-R1-LEFTUP 70,000) with every press down; DOOR poke kinds 17 and 18 (`TPN=6000`) and the state-8 poke (`--state-at pass:9000 8 0`) reach `frames 20000`; the SPAWN poke still ends with the pre-existing `0x87654321 is not in PS1 RAM` abort (no real class byte). The second-door route stops at `main:Model_table_entry_set`.
- **Next:** `main:Model_table_entry_set` (96 B, `model_tables.c`; called with the model address, an index and an 8-byte entry: the writer of the model's per-entry colour), then `func_801073F0` (152 B, the door handler's state 2), the states 3 and 7 (`func_8005C150`, `Player_post_request`) and whatever the run meets after; the item 4 runs once the loop is past these.

## m7-userpath53 (decomp lane, r1): past `main:Model_table_entry_set`, into the area behind the second door

- **`main:Model_table_entry_set`** (96 B, `src/main/model_tables.c`; called from `st00:Stg_step_ruin_model_pulse`+0x14c with the model address, the packed index and an 8-byte entry): **MATCHING** after the permuter (30 min, 12 jobs; the base C scored 60, two lines). The writer twin of `Model_table_entry`: the same address arithmetic (top byte of the index picks a word of the model's table at +0x70, byte 1 a 0x14-byte row, byte 2 a word of the row at +0x18 whose value is the entries base, byte 0 a 12-byte entry), then the first two words of the buffer are stored at the entry. The two differing lines were the `andi 0x3FC` of the third index byte, which the original places after the row multiply while gcc puts it right after the shift (the same two lines that keep the sibling `Model_table_entry` FUNCTIONAL). **What the permuter found:** a first read of the row word through the *unmasked* shift (`(index >> 14)` with no `& 0x3FC`) whose value is never used, followed by the real read with the mask; the compiler drops the dead load and the schedule of the shifts and masks is then the original's (the same line pair as a dead `u32 entries = (arg1 >> 14) + 0x18` or `block + (arg1 >> 14)`, which give 4 lines: it is the load that matters). Written out in the source with a codegen note. **Cost on the PC:** `ps1_to_host` is not dropped there, so the dead read translates `block + row + (index >> 14) + 0x18` (at most 0x3FFFF bytes past the row); the game's indices keep it inside the RAM (callers pass `key | 0x10000`). Not worth a `FUNCTIONAL` tier; if the PC lint ever objects, this is the line to look at. Tried by hand before the permuter (all worse, 11 to 22 lines): `hi = arg1 >> 14` as a local, the row and column as separate locals, `u8 *` and `u32 *` row pointers, `col[6]`. The caller's buffer is `u8 *` (`Eight.b` in `func_80116750`), the function copies it as two words (`/* PS1-layout */`, the caller's buffer is word-aligned on the PS1 and on the PC alike).
- **The stop after it: `main:func_80048A40`** (92 B asm, `src/main/collide_moji_hud.c`, a file **mml-coder3 holds this round**, so it is recorded, not committed): the scene record's phase 2 handler (`D_8008A778[rec[4]]` dispatched by `Scene_door_dispatch`, reached from `Scene_step_transition` / `Game_play_state`): it ends the door transition: `Actor_work_clear(D_800B51B0)`, the word at `D_800B51B8` (the player record's +8) := 0, `D_800A395C` := 1, `func_80039820()`, clears scene flag 0x7B3 (`func_8001DCD0`), `rec[0] = 0`. State at the stop (gdb `STOP` line): `stage=0 entry=2 pos(-256,-1,6560) rot=2048 scene=(1,0,2,0) reqmode=0` (phase 2, step 0). **A ready patch** (MATCH, `tools/diff.py func_80048A40`) is at `/home/chris/MML1/.team/m7-userpath53-r1-func_80048A40.patch`: it declares `extern u8 D_800A395C[]` (a byte of main data, `[]` so that it is not `$gp`-relative at `-G32`; `cd_loader.c`/`game_states.c` declare it as a scalar in their own `-G0` units) and `extern u32 D_800B51B8[]` (the player record's word +8 as a symbol of its own, which `plwork.h` asks not to do: the word is `((u32 *)D_800B51B0)[2]`, which the diff reads as a different relocation symbol, so the review should decide the spelling). Not in the tree.
- **With the patch applied locally (not committed; the measurement only):** the second-door route no longer stops: `pc_game: frames 16000 reached` and `frames 20000 reached` with **no `pc_missing`**; the player stands at `(-256, -1, 6560)` heading 2048, stage window of the destination, and nothing moves with no input (the F6 samples are constant from call 8000 on to 18750). With `--press pass:12000 UP,600`: the player walks to `(-256, -193, 8671)` (y falls by 192: a slope or stairs) and stays there; a CIRCLE at pass 14000 changes nothing. `st00:func_801073F0` (152 B) and the door handler's states 3 and 7 (`func_8005C150`, `Player_post_request`) were not reached by any of these runs (they would have been `pc_missing` stops).
- **Not done, why:** the six-function cap is not the limit (one function converted); the second function of the run is in the other lane's file. After the patch is merged, the area behind the door runs on the PC with these two presses.
- **Next:** merge the `func_80048A40` patch (with `D_800B51B8` settled), then walk on in the new area (more presses: the stairs' top, objects, an exit back), `st00:func_801073F0`, states 3 and 7.

### `main:func_8002CA10` (m7-card-t9zl; MATCHING since m7-card-t9zm)
Was FUNCTIONAL (`NON_MATCHING` C, test `src/pc/functest/func_8002CA10.c`, 264 B) at the main `-G32`: the count word `Shadow_queue_count` had to be `extern s32 Shadow_queue_count[]` there (a scalar would be `$gp`-relative; the PC link needed the `[]` too), and cc1 then kept one address register for it, the same class as `Frame_vsync_cb`, `func_8002C794`, `Shadow_queue_actor`, `func_8002CB18`. **Measured on the committed T9zl source (the `QueueRec`-field spelling with the count as `Shadow_queue_count[]`): `tools/diff.py func_8002CA10 --nonmatching` is 49 differing lines, 236 B against 264, score 3227, at the configured `-G32` and at `-G 0` alike** (the 31 lines / 272 B this paragraph first quoted for the T9zl form were not reproducible on the committed source). **MATCHING now**, after the approved `-G0` cut of `stage_sounds.c` (D1 amendment 2026-10-18, ninth, `src/main/shadow.c`, `docs/compiler.md`): with the count as a plain scalar (`extern s32 Shadow_queue_count;`, read three times by its full address: `lui`/`lw` each time) it matches byte for byte **only in the field-array respelling** (`Shadow_queue` as `u16 *` and the five `Shadow_queue_ground_y/04/06/08/0A[n * 6]` halfword stores, in the load / store order of the old C, with the scalar count). The T9zl report's "matches at `-G0`" was a `diff.py func_8002CA10 -G 0` without `--nonmatching`, which only compares the `INCLUDE_ASM` with itself; the committed T9zl `QueueRec` spelling is 49 lines off at `-G0` as it is at `-G32` (above), and the field-array respelling is what matches at `-G0`. The same respelling at the main `-G32` is not a match either (`tools/diff.py func_8002CA10 -G 32`: 15 differing lines, 252 B against 264, score 375: the scalar is `$gp`-relative there), so the cut is needed. The test stays as a regression test.

### `main:func_8002FBF4` (now `Pool_free_below_entry_area`; m7-card-t9zl)
FUNCTIONAL (`NON_MATCHING` C with the plain `INCLUDE_ASM` in the `#else`, test `src/pc/functest/Pool_free_below_entry_area.c`, 640 B): the pools' clean-up (six loops over the live slots of D_8009F108, Pool_class40_records, Pool_child_effect_records, Pool_class60_records, Pool_class80_records (two banks) and Pool_classE0_records; a live slot whose pointer word is at most `ENTRY_AREA_BELOW` gets `func_80052528` (not for Pool_class80_records) and the pool's release). **Committed form, `tools/diff.py Pool_free_below_entry_area --nonmatching` on a fully built tree (the linked ELF resolves the relocations; the fix-round tip, with the unused `u8 *` parameter): 30 differing lines, 620 B against 640, score 675** (the T9zl review measured 31 lines, 620 B, score 680 on `f84e098e`; the 19 lines / 610 quoted in T9zm r1 reproduce only when the diff cannot resolve relocations from the ELF, a comparison mode and not a source change). The five in-use words (`Pool_child_effect_in_use`, `Pool_class20_in_use`, `Pool_class40_in_use`, `Pool_class60_in_use`, `Pool_classE0_in_use`) are **scalar `u32`** in the committed source, which loads them `$gp`-relative where the asm uses `lui`/`lw`. **Experiment, not committed:** declaring them `u32 []` (the asm reads them by `lui`/`lw`; it would touch only the NON_MATCHING-only `func_8002E7A8`, `Pool_apply_flags`, `func_8002F420`) gave 9 differing lines, score 60, size equal (640 B) (measured in T9zl/T9zm r1 without the linked ELF's relocations; not re-run on the fix-round tip); everything tried below was tried on that experimental form. The only difference left there is in the bank loop of Pool_class80_records: the original keeps the record pointer in `$s2` and the slot counter in `$s0`, mine the reverse. Tried without effect: four declaration orders, a separate `rec2`, advancing `rec` at the loop's end, do-while forms, `rec = base + i * 0x900` (668 B), `u32 j`, `j != 0x20`, a per-loop limit variable; the `j = ENTRY_AREA_BELOW;` before the first loop's `if` (a permuter find) fixed the first loop's `$s1`/`$s2` swap, and indexing the bank words (`Pool_class80_in_use[i]`) rather than stepping a pointer fixed the `lui` order. Permuter: 25 minutes on the first version (best 180) and 10 on the score-60 version (no improvement). A register choice of cc1 in one loop, not a layout question. **Update (m7-lane6big1, 2026-10-23): MATCHING** (`docs/hard/hard-m7-lane6.md`): the in-use words as `[]` externs, the bank loop with a record pointer of its own, the first loop's `j = ENTRY_AREA_BELOW` device dropped; the test stays (PASS).

### `st05:func_8011B0B4` (m7-card-t9zl)
FUNCTIONAL (`NON_MATCHING` C with the plain `INCLUDE_ASM` in the `#else`, test `src/pc/functest/st05_func_8011B0B4.c`, 792 B): entry 3 of `D_80131988`, the state machine of the object that `func_8011ADB4` sets up (eight states by the byte `f09`). **Near-match: 24 differing lines, 788 B against 792, score 460** after the 45-minute box and a 30-minute permuter run (155,000 iterations; best 250 by the permuter's own score, which is the same code as the score-460 source: it found `t = 1; obj->state = t;` in state 5, 705 -> 460). What matches: the jump table (needs an explicit `case 0:`, so that the table has eight entries from 0), the sub-block pointer (`u16 *sub` = `obj + 0x440`: the flag word `sub[0]`, the counter `sub[2]` read `lhu` for the call test and the decrement and `((s16 *)sub)[2]` for the zero test, which gives the original's `lh`), the shared tail of states 4 and 6 (`goto set_height` for `f20 = pos.y << 16`), the 14-halfword loops. What differs, all in states 4 and 5 (the three fixed-point words `f1C`, `f24`, `f20` from `pos.x`, `pos.z`, `pos.y`): in state 4 the original loads `pos.x` before the `li 3` / `sb f09` pair (into `v0`) and `pos.z` after it (`v1`), cc1 loads both after and swaps `v0`/`v1`, and the original keeps `lh pos.y` ahead of the `sll` of `pos.z` so that the `f24` store lands in the delay slot of the jump to the shared tail (4 bytes more than mine); in state 5 the loads of `pos.y` and `pos.z` and the stores of `f20` and `f24` are in the opposite order. The rest of the differences are the branch targets that move with those 4 bytes. Tried: `u8 *sub`, `obj->f440` (the original keeps `s1` live, so the pointer form is right), the decompiler's `goto block_21` form, `u16 t` for the decrement. Reached after `f09` := 4, `f0A` := 0 on `func_801228EC`'s object (the stop after `Pool_free_below_entry_area`; `func_8011A9EC` calls it through `D_80131988[3]`).

### `st05:func_8011E92C` (m7-card-t9zl; MATCHING since m7-swfix14: the colour stored in each branch)
FUNCTIONAL (`NON_MATCHING` C with the plain `INCLUDE_ASM` in the `#else`, test `src/pc/functest/st05_func_8011E92C.c`, 488 B): the per-step handler of the object that `func_8011EB14` sets up (entry 6 of the ObjCall table `D_8012D9A4`; it calls the state handler `D_80131B10[f08]` on the record: a one-argument `StgFn` call since the T9zl fix round, as the three handlers are defined; the asm also leaves the two words in `$a1` / `$a2`, which none of them reads). **Near-match, `--nonmatching` on a fully built tree (linked ELF): 11 differing lines, score 55, the same size** with that call (the T9zl review measured 13 lines, score 65 on `f84e098e` with the three-argument call; the 7 lines / score 35 quoted in T9zm r1 reproduce only when the diff cannot resolve relocations from the ELF, and the 6 lines / score 30 first quoted were an earlier form), after the 45-minute box and a 12-minute permuter run (86,000 iterations on the first form): a register swap of the allocator. Of the two swaps found on the first form, (2) below (the `+0x510` halfword in `a3` for `a0`) is gone with the one-argument call; (1) remains. (1) The colour `0x15E` is built in `v0` by the original (`li v0,0x3126` / `0x3547` / `0x4210`, then `sh v0,0x15E(s0)`) and in `v1` by cc1; (2) the halfword `+0x510` that is copied to `+0x512` is loaded into `a0` by the original and into `a3` by cc1 (the loads of `+0x50C` / `+0x510` come in the same order, so the code is otherwise identical). Tried: the colour as `s16`, `s32`, `u16`, `u32` (`u16` costs 7 more lines), direct stores to `f15E` in each branch (5 lines but score 415: a different branch layout), the colour block after the first block copy, the two handler words in locals, `+0x510` loaded into its own `s16`. The permuter's one-pass `do {} while (0)` around the handler call changed nothing.

### `st05:Stg_anim_palette_step` (m7-card-t9zm)
**MATCHING since m7-farmperm3 (2026-10-23)**: a farm permuter hit; `len = to; to_g = len & gmask;` (the length local holds the destination word first) was the missing step. The text below is the history. FUNCTIONAL (`NON_MATCHING` C with the plain `INCLUDE_ASM` in the `#else`, test `src/pc/functest/st05_Stg_anim_palette_step.c`, 500 B): the palette step of an animation slot (called by `func_8012D5B4` after the tick). The table entry `D_80137CF4[f03 * 3]` gives a start index, a count and a mode. Mode nonzero: each of the count halfwords of `D_800AD168` is blended per 5-bit channel from the colour at `f14` towards the one at `f18` by `fD / fC` (division towards zero), with bit 15 set. Mode 0: on the entry's first tick (`fD == 0`) it copies the `f14` words with `Memory_copy_blocks32`, count / 16 blocks of 32 bytes. **Near-match: `tools/diff.py func_8012D61C --nonmatching` is 20 differing lines, score 125, same size**: only the `a1` / `a2` register swap (`from` against `len`). The form that got there is the permuter's (30 + 25 min runs): `s32 pad[4]` for the 0x30 frame, the constants `gmask = 0x3E0` and `bshift = 10` as locals, the store through `((u16 *)D_800AD168)[start + i]` with `| ~0x7FFF`, and `do {} while (0)` in the copy branch. Declaration order and type variants (`u32` for `from` and `to`, loads in another order) did not help; `u32` made it worse. The asm traps (`break 7`) on a zero tick length `fC`; the C would divide by zero, which the game never gives it (the length is the duration of a script entry; the test does not use it).

### `main:Hud_row_take` (m7-card-t9zn)
**RESOLVED, MATCHING since m7-swfix24** (each store as `Hud_work[0].row[i + 2].field` through the `Hud` union's row view, the word +0x10 through `Hud_row_words`; docs/hard/hard-m7-swfix24.md). Was: FUNCTIONAL (`NON_MATCHING` C with the plain `INCLUDE_ASM` in the `#else`, test `src/pc/functest/Hud_row_take.c`, 200 B): takes a free row of the three 0x24-byte rows at `Hud_work + 0x48` (a leaf; the callers are the overlays' spawn code: st05's `func_80101C24` and `leashed_route_actors.c`, st0a's `woods_boss.c`). **Near-match: `tools/diff.py Hud_row_take --nonmatching` is 30 differing lines, same size, score 405** (measured on the final tree `c2711d67` with the linked ELF current; the 24 lines / score 370 of the first report were an earlier spelling or a stale ELF): only register allocation (the original keeps the loop's offset in `t0` with a per-iteration copy in `v1`: `move v1,t0` at the top and `addiu t0,v1,0x24` in the branch delay slot, `i` in `t1`, the fifth argument in `t2`; cc1 merges the copy and puts `i` in `v1` and the argument in `t1`) and where the second read of `Hud_rows_taken` is scheduled (the original loads it first in the found block). The form that got there: `u32 i` (the permuter's find, 565 → 310 → 370 in the final spelling), the scan as a `for` with `goto found` and the stores after it, `cur`/`off` as two variables (the compiler merges them). Tried and worse: the offset as `(i + 2) * 0x24` over a struct view (shifts instead of the running offset, 188 B), `while`/`do while`, the found block inside the loop (strength-reduced bases, 204 B), `break` and a test of `i` afterwards. Permuter 16 min (the box is 30), score 310 at best. The asm is a leaf; the test needs no stand-in.

### `main:func_80048A40` (m7-card-t9zo)
FUNCTIONAL (`NON_MATCHING` C with the plain `INCLUDE_ASM` in the `#else`, test `src/pc/functest/func_80048A40.c`, 92 B): phase 2 of the door transition (mml-coder2's stop of m7-userpath53, which left the match as a patch because `collide_moji_hud.c` is lane 3's). The patch matched with `extern u8 D_800A395C[]` (an array so the byte store stays `lui`-addressed at `-G32`) and `extern u32 D_800B51B8[]` (a word store at the player record's +8); the userpath53 review rejected both declarations. **The type-correct forms do not match: `tools/diff.py func_80048A40 --nonmatching` is 9 differing lines, 112 B against 92 B**, from two causes. (1) `D_800A395C` as the main scalar `extern u8` (as in `cd_loader.c`, a `-G0` file) is `$gp`-relative at `-G32` (`sb v0,%gp_rel(D_800A395C)($gp)`), the original has `lui at; sb v0,%lo(...)(at)`; no scalar form changes that, only a `-G0` block (a decision gate) or an incomplete array (rejected here). (2) The original clears the four bytes +8..+0xB of the player record with one `sw zero` (an old word-typed access); `PL_WORK` has `kind`, `f09` and `pad0A[2]` there, and four byte stores are what the compiler emits (`lui at; sb zero,...` four times, +20 B). A union view of the four bytes in `plwork.h` would give the word store (not tried: it would still leave the `$gp` byte). The C written is the type-correct one; the test pins the asm's order of effects (the callees' view of the three written places at each call) and that rec[0] is cleared last (also when `rec` points at a written place).

### `st05:func_8011DA0C` (m7-card-t9zo); MATCHING since m7-swfix16 (each store indexes a real member array with its own `i * 3 + n`; docs/hard/hard-m7-swfix16.md)
FUNCTIONAL-first (`NON_MATCHING` C with the plain `INCLUDE_ASM` in the `#else`, test `src/pc/functest/st05_func_8011DA0C.c`, 1,004 B; a stop of the T9zk poke pair's run, over the 1,000 B line, so no matching box was spent): the damage step of the stage object that `func_8011AFA0` steps (called while bit 1 of the flag halfword `f440` is set). `tools/diff.py func_8011DA0C --nonmatching`: **170 differing lines, 744 B against 1,004** (score 11,028). The size gap is structural: the original compiles the eight rows as **two separate loops** (rows 0..3 and 4..7, each with its own copy of the sound call and of the three halfword stores) and the ninth row and the mode-3 loop as further copies; the C folds rows 0..7 into one loop over `i & 3` (the first-of-group test `(i & 3) == 0`). A matching attempt would write the two loops out and the `hp -= dmg` / `sum += dmg` order with them; not tried. The C is checked against the asm by the test (4,043 checks, 29 flawed models rejected, 24 hand mutations of the production C rejected).

### `st05:func_8011D1E0` (m7-card-t9zp)
FUNCTIONAL (`NON_MATCHING` C with the plain `INCLUDE_ASM` in the `#else`, test `src/pc/functest/st05_func_8011D1E0.c`, 928 B; a stop of the T9zk poke pair's run, the object's next move by its state f09, called from `func_8011AFA0`). Matching tried for the 45-minute box plus a 25-minute permuter run: `tools/diff.py func_8011D1E0 --nonmatching` **83 differing lines, 900 B against 928** (score 2,790; an earlier hand-written shape reached 54 lines / 904 B but read worse). What is left: the original keeps a separate copy of the wanted angle in `a3` (`andi v0; move a3,v0 ... move v1,v0`), increments it in place and does **not** merge the tails of the two angle arms; the compiler CSEs `a3 + 0x1000` and merges them. The `s16 want` copy, a precomputed `alt`, nested-if against else-if, tail duplication without `goto` (it helped) and a `goto` for state 5 -> 7 were tried; the permuter's best (860 B) moved the position copy into the `if` and was wrong. The jump table `jtbl_80100548` is the same eight entries, shifted by the size gap. The C is checked against the asm by the test (6,067 checks, 43 flawed models rejected, 15 of 16 hand mutations of the production C rejected; the sixteenth, `<=` for `<` in the arm for a heading at or below the angle, is equivalent because that arm compares a value 0x1000 above the gap with the gap).

## m7-swfix2 (swfix lane, r1): the give-ups that stayed asm

- **`st14:func_8010D984`** (`boss_and_lake_group.c:332`; the symbol split stays as it is: `func_8010D984` is 0x70 bytes (plus an alignment nop) and `func_8010D9F8` 0x38, because `st14:St14_call_stale_tail_at_square_offsets` calls `func_8010D9F8` with `jal`, and the PC closure needs it defined; a try to merge them (`97b00859`) was reverted). The two symbols are one function: `func_8010D984` ends mid-statement (it loads a halfword whose store is the first instruction of `func_8010D9F8`, and its early-out branch targets inside `func_8010D9F8`), and the call to `Sound_queue_command_at` and the epilogue are in `func_8010D9F8`. **Experiment, not the cause of the retained split:** the combined 0xA8 body matched as `s32 func_8010D984(StgRec *, s8)` ending `return Sound_queue_command_at(id, &pos);`, which needs `Sound_queue_command_at` (`src/main/cd_loader.c:1252`, `include/stgqueue.h:8`) to return `s32` (all main callers ignore the result). That alone does not unlock the retained split: C for `func_8010D984` cannot end in the middle of the statement and jump into a second symbol, so it also needs a way to represent the shared tail while keeping `func_8010D9F8` as a separately referenced entry point (open), besides the main return-type change. Both stay asm for good (user decision 2026-10-30).
- **`Bearing_step_yaw`'s fourth parameter** (`s16 lim`, `include/stgturn.h:8`, `src/main/pool_bearing.c:293`) must be `s32` for the family F487f3de9 (st09 `func_80101EA8` and copies). The overlays redeclare the prototype locally (e.g. `st14/boss_and_lake_group.c:1151`), so the change is main + every redeclaration; not tried to the end.
- **`func_80030628`'s fifth parameter** (`s16 arg4`, `include/actorhelpers.h:10`, `src/main/model_tables.c:1193`) must be `s32` for F915b2861 (st0c `func_80106FAC`, 3 copies), F1d3f9c3b and F76b209a9 (st0c `func_80107640`); main callers `src/main/fog_chase.c:304` and `:317` pass `(s16)arg2` and would pass `s32`.
- **`st0d:func_801042D0`** (0x174, with `st0b:func_80111E90`): the whole body is written; 17 lines off, only the call `Stg_rowtab_create(arg0, 2, p)`: the target passes `p` in a2 and again at 0x10(sp) and 0x14(sp) with a3 not set, a 5-argument call of a 3-parameter definition. A prototype with extra parameters sets a3 (or spills to another slot); not reproduced.
- **`st1d:func_80100920`** (0x518): complete draft, 3 lines off (score 65): `sh 0x434` is stored two instructions earlier than in the target (before the `Stage_class_40_kind_table` table load). Moving `code = 0xA0` into the else arm and a local `StgPos *at` set in both arms of the compare, plus the statement order pos0, pos1, pos2, fix0, fix1, fix2 in each block, got there; a local `acc` for the sum worsens it (score 890); a 10-minute permuter run found nothing better.
- **`st0b:func_80110058`** (0xB4, + `st0a:func_80110878`, `st17:func_80111298`, `st19:func_8010A6D8`): the register assignment is right with `arg1 &= 0xFF` and the OR chain in the order `(g | 0x2E000000) | (arg1 << 16)) | arg1`, but cc1 hoists the `andi` of the first channel above the second channel's arithmetic. The permuter's best (75) re-stores `f8C` twice, not an honest form.
- **`st19:St19_pos_in_xz_box`** (0x6C; two `StgPos` by value and two `s16` offsets): 13 lines off in the prologue's spill order; the permuter (6 min) best 225.
- **`Ffae2abc5`** (st1a `func_80110090`, st1d `func_8010B988`): 58 lines off in the first hand conversion; the st1a table calls it `StgFnU8(u8 *)`, st1d `StgFn(StgRec *)` through `D_80114DC0`.

### `main:Stage_idx_damage` (m7-card-t9zq); MATCHING since m7-swfix16 (the IDX record through the literal address `STAGE_IDX`; docs/hard/hard-m7-swfix16.md)
FUNCTIONAL (`NON_MATCHING` C with the plain `INCLUDE_ASM` in the `#else`, test `src/pc/functest/Stage_idx_damage.c`, 156 B; a stop of the T9zk poke pair's run, reached from `func_80037738`'s hit-mask step: the damage to an IDX record). `tools/diff.py Stage_idx_damage --nonmatching` shows **1 differing line (score 10)**: the `addu at,a3,at` that forms the address of the record's node word `D_8015C008 + 12 * n` comes out `addu at,at,a3` (the same operand-order class as `func_8003AC9C`, `func_800110EC` and st05 `func_801008F4`). Everything else is the original's: the base `0x8015C006` loaded by `lui/ori` before the `andi` (a `MEMMAP_PTR(STAGE_IDX + 6)` base, not the symbol `D_8015C006`, which gives `%hi/%lo` late), the `left <= 0` arm first with the store arm last. Tried: `u8 D_8015C008[]` indexed by `arg0 * 12`, `&D_8015C008[arg0 * 12]`, an `IdxRecord *` (the constant base folds into the offsets, 14 lines), a `u32 D_8015C008[]` with `[arg0 * 3]` (a type conflict with the later declaration), and the permuter (15 minutes, 100,874 iterations, nothing under the start of 10).

## m7-swfix3 (swfix lane, r1): the main prototype fixes and what they unlocked

- **`Bearing_step_toward_angle`** (`src/main/pool_bearing.c`, FUNCTIONAL): returns `s32` now (`return (s16)r;`, the asm sign-extends itself; commit `e4a6b7b6`). It still does not MATCH (score 110), so it stays FUNCTIONAL with its equivalence test; the 18 overlay callers were retyped byte-identically. The 7 wave-22 entries of `main_Bearing_step_toward_angle_s32` are MATCHING (st1b `func_801054DC`, st08 `func_80106910`, st06 `func_8010C698`, st03 `func_8010BB0C`, st0a `func_801077D4`, st10 `func_8010558C`, st12 `func_801046B8`).
- **`Sound_queue_command_at`** (`src/main/cd_loader.c`): the declared return type is `s32` in every declaration, but the definition **returns no value** (its body is wrapped in `if (queue_tail != Effect_sprite_queue) { ... }` and falls off the end): the original leaves `v0` as the last call left it, and a `return` of any value changes main's codegen. The precedent is `weapon_attacks.c:243` (a warning, no `return`). The functest wraps follow the type.
- **`Bearing_step_yaw`'s fourth parameter** `lim` is `s32` (`stgturn.h`, the main definition, the overlay prototypes, `wraps.h` `FtTurn`, `wraps.c`, the functests `st00_Stg_actor_charge_at_player` and `st05_Stg_turn_shoot_substate`); byte-identical.
- **`func_80030628`'s fifth parameter** is `s32` in the prototype (`actorhelpers.h`); the definition in `model_tables.c` stays an **old-style (K&R) definition with `s16 arg4`** (6 lines instead of 1): a prototype with `s16` for the fifth parameter would conflict with the `s32` the overlays call it with, and a prototyped `s32` definition changes the callee's code; with the old-style definition the parameter arrives as an `int` (default promotion) and is narrowed to `s16` inside, exactly as the original does, and the two main callers (`fog_chase.c:304`, `:317`) stay untouched. The lint counts the 15 acknowledged sites as before.
- **F915b2861** (st0c `func_80106FAC`, 804 B; copies st0a `func_8010A02C`, st10 `func_80106CD0`, st11 `func_801058E8`): NOT matched. About 45 min by hand plus a 25 min permuter run; best valid score 1371. The register allocation is the whole difference: the target keeps the record in s1, `rec + 0x2E8` in s0 (reused for `pl + 0xC4`), the object in s2, `&D_800B51B0` in s3 and the constants in s4 and s5; every form tried moves one of them (the permuter's 365, 640 and 840 outputs rewrote the semantics). Left as `INCLUDE_ASM`; the prototype `void func_80106FAC(StgRec *);` stays before `func_80107640`, which calls it.
- **`st14:func_8010D984`**: unchanged (asm). It is one function with `func_8010D9F8` (0xA8 B together) and `st14:St14_call_stale_tail_at_square_offsets` calls `func_8010D9F8` mid-function; the merge (`97b00859`) was reverted before and m2c fails on it. The `s32 func_8010D984(StgRec *, s8)` prototype is not needed until it is converted.
- **Converted this round (MATCHING)**: F487f3de9 (st09 `func_80101EA8`, st1d `func_80103FD8`), F1d3f9c3b (st0c `func_80107E84`, st0a `func_8010AF04`, st10 `func_80107BA8`, st11 `func_801067C0`), F76b209a9 (st0c `func_80107640`, st0a `func_8010A6C0`, st10 `func_80107364`, st11 `func_80105F7C`), st1a `func_80123260`, st06 `func_80101470` (0x5C8), st14 `func_80101F2C` + st13 `func_80105A5C`, the homing-projectile step (st19 `func_80109304`, st10 `func_80109E50`, st06 `func_8011B998`, st17 `func_8010FEC4`, st0b `func_8010EC84`; st0b's empty/wrapper table handlers `func_8010F0FC`, `func_8010F158`, `func_8010F1B4`, `func_8010F1D4` take the `StgRec *` the table calls them with), st09 `func_801144E8` (its empty handler `func_80114A10` took no parameter; the three other st09 files redeclare it now). `needs_header_other` is done (4 of 4). The step functions st1b `func_801054DC`, st08 `func_80106910`, st03 `func_8010BB0C` and st06 `func_8010C698` take the table's second argument too (`s32 *`, `u32`, `s32`, `s32`; unused, as the tables call them), the empty and wrapper handlers of the homing families (st19, st10, st17, st06) take the `StgRec *` the tables pass; `tools/tablecheck.py` has no finding that `ec6f106e` did not have (611 findings there, 610 now: st0b `func_8010F0FC` is gone).
- **`near_miss` left** (the swarm's reasons are in `.team/swarm/pool-run22.json`; the drafts were not saved, so each restarts from m2c): st06 `func_801177D0` (1 spot: the first `sh f4C` in the clamp uses the pre-copy `v0`, ours fills the `bnez` delay slot), st09 `func_80111650` (2 lines: `addu` operand order (idx,s1) vs (s1,idx) in the two byte-store loops), st0b `func_801048FC` (3 lines: the `f09` toggle loads `f09` into `v1` and the constant 2 into `v0`), st1a `func_8011B000` (8 lines: `u16` at 0x444 loaded twice), st0b `func_801058E4` (11 lines), st08 `func_801105AC` (12 bytes, case 5), st0c `func_8010695C` (6 lines), st0c `func_80100168` (19 lines), st0b `func_8010FC18` (22 lines), st06 `func_80106B98` (26 lines), st06 `func_8010E4C4` (37 lines), st17 `func_80115C24` (39-46), st1a `func_8012AE60` (45), st17 `func_8010DD10` (16), st1d `func_801109A4` (52), st09 `func_801179AC` (52), st1a `func_80124158` (64), st1d `func_80111D78` (67), st0e `func_8010918C` (77), st10 `func_80106680` (102), st17 `func_801121CC` (103), st0b `func_80117F30` (144), st1a `func_8011DE9C` (2 spots). The common causes: the near-object pointer returned by `Nearobj_lookup_id` copied to `a2`/`a1` right after the `jal` where the original keeps `v0` live (st1d, st09, st1a, st0e), and a halfword/byte load the scheduler hoists above shifts (same four).

## m7-swfix4 (swfix lane, r1): the wave-22 near-misses, closest first

- **st0b `func_801048FC`** (`src/ovl/st0b/scene_and_near_actors.c`, 2076 B): NOT matched; left asm. Best valid form: size matches, **score 30, 6 differing lines**; four of the six are only the symbol spelling of one address (`D_8011AB56`/`D_8011AB58` in the target against `D_8011AB54+2`/`+4` in ours: the same address once linked), so the whole real difference is one register: the toggle `if (f09 == 0) f09 = 2; else f09 = 0;` loads `f09` into `v1` in the target (`lbu v1,9(s2); bnez v1; li v0,2`) and into `v0` in ours. Tried: if/else swap, ternary, switch, a local for the constant, a local for `f09`, `f09 += 2`-style forms, a halfword clear, the constant declared earlier. **Lesson (worth keeping):** declaring the table `extern s16 D_8011AB54[];` and reading `D_8011AB54[0..2]` instead of three scalars `D_8011AB54/56/58` fixed the scheduling of the loads around the `sh` store (420 -> 30): array/struct memory is MEM_IN_STRUCT_P, so the scheduler does not hoist the load over the store. The permuter's only change (the `PS1_FN(StgFn, D_8011AB08[arg0->f09])(arg0)` call before the `i = 0; bit = 0x10; tab = D_8011AB30;` initialisers) is honest and natural. The best form is saved outside the repo; to retry, start from the above. **m7-stagesingle2 (2026-11-01):** the FUNCTIONAL body is now 10 lines (score 60, size matches) through a typed component index; the rest is the parts-loop `li` order and the `f09` toggle register (`docs/hard/hard-m7-stagesingle2.md`).
- **st0c `func_8010695C`** (`src/ovl/st0c/turning_and_leashed_actors.c`, 1328 B, the heading/turn handler with modes 0, 1, 2): NOT matched; left asm. Best valid form: size matches, **score 590, 13 differing lines** (from 7725 / size 1228 after the first draft). What worked and should be reused: (1) the parameter is `StgRec *` (one pointer; the caller `func_80106E8C` passes `arg0`, prototype `func_80107640(StgRec *)` before it); (2) the `a3 = cond ? 6 : 0x18` selector must be written as **two calls** (`if (c) r = f(..., 6); else r = f(..., 0x18);`, each with its own `ang = (s16)...; cur = (s16)...;` loads inside the arm): the original's tail-merged call shares `addu/jal` and duplicates the argument loads in both arms; (3) the 8-bit counters (`c = *(s8 *)p; if (c == 0) { call; p = 0x18; } else p = c - 1;`) need a **separate `s16 k = c;` copy before the test and `k - 1` in the else arm**: that gives the original's single `lb` and the `move v1,v0` in the `bnez` delay slot (a `u8`/`s32`/`s8` copy gives `lbu`+`addiu` hoisted); (4) the block at 0x2E8 is `StgBlk2E8 *s` (existing struct, fields f46/f48/f49 added in the padding: `s16 f46` timer, `s8 f48`, `s8 f49` counters); (5) the frame is 0x38 bytes larger than the code needs: an unused `s32 pad[14]` local gives exactly the original frame (precedent: st00 `sprite_palette_anim.c`); (6) the mode-2 result variable is the one the mode-0 `turnB` uses (s1), and the mode-2 sum `f56 + (s16)f32C` goes through a local (`lh`, the permuter's find at 25 min, score 290 on its scale). **Obstacle (13 lines):** (a) in mode 1 cc1 folds the first `s->f44` read and the first `s->f48` block into `s2`-based addresses (`lh 0x32c(s2)`, `lb/sb 0x330(s2)`), the original keeps them `s3`-based (`0x44(s3)`, `0x48(s3)`); the same fields in the later sites do come out `s3`-based and the `0x49` counters too, and nothing tried changes the folded ones (typed struct member vs cast arithmetic, `s` assigned in each mode block, the reads moved first, separate `if`s instead of `else if`, the mode-0 counter through `s`); (b) the two `sb v0,0x48(s3)` stores that follow the `nv` join are scheduled after `move a0,s2; move a2,zero` instead of first (6 lines). The best form is kept outside the repo (a 209-line patch); the permuter (25 min, 70,000 iterations) found only the `sum` local.
- **Matched in this round, lessons kept here** (st1a `func_8011B000`, commit `8d5a8dbc`): (1) an `s8` field the code treats as a step counter (`fAC`, declared `s8` in `StgRec`) is read and compared as `*(u8 *)&obj->fAC`: the signed field gave `lb` + `sll/sra` and also an 8-byte stack slot (the frame was 0x38 against 0x30); (2) two reads of one halfword with a store through another base between them (`f4E` through `obj`, the countdown through the `+0x440` block pointer) are **not** merged by cc1, so the original's two `lhu` come from `f4E = (0x10 - (u16)t->f04) * 4; n = (u16)t->f04 - 1; t->f04 = n;` (an inlined `t->f04 -= 1` or a single local merged them); (3) a 6-argument call whose inner calls are nested in the argument list (`func_8002FFC4(..., func_80031198(..) & 0xFFF, (func_80030374(..) - 0x100) * 0x10, 0, 0)`) kept the callee-saved registers in the original order where a separate `ang` local cost one more register; (4) `s16 y` for the ground height keeps the raw return value in `a0` (the sign-extended copy is only for the compare and the shifted store).
- **st0b `func_801058E4`** (`src/ovl/st0b/scene_and_near_actors.c`, 1252 B, state machine with cases 0..2 on the block at +0x380 and the words at +0x454): NOT matched; left asm. Best valid form: size matches, **score 70, 11 differing lines**, six of them only the symbol spelling (`D_8011AB60/62` against `D_8011AB5C+4/+6`). The real rest: (a) the load of `D_8011AB5C[3]` and the `sh 0x56` use `a1` where the target uses `v1` (3 lines): a shared variable `dx` for the heading and the x distance fixed the compare block but moved this register, a separate `heading` local fixed the register but broke the compare block; (b) the slot-clear loop adds `(row*8 + base) + k` in the target and `(row*8 + k) + base` in ours (4 lines). Reusable: arrays for `D_8011AB5C` (MEM_IN_STRUCT_P) stop load hoisting; `(u16)` casts and `(n << 16) == 0` (not `(s16)n == 0`) give the `sll`; the `(D_8011ABA6[..] << 2)` index form fixes `addu v0,s1,v0`; `px`/`pz` locals plus one scratch `dx` keep `(x+0x200)-vx` from folding into `x-(vx-0x200)` (the permuter found the shared-variable trick). Three permuter runs (30 + 15 min) did not go below 70. New types `StgSub380W` (0xE4) and `StgTail454` (0x10) were needed. **m7-stagesingle2 (2026-11-01):** the FUNCTIONAL body is now 37 lines (score 680, size 1252/1252): in case 0 the `sequence += 2` store between the two `f380` read-modify-writes stops CSE merging them (the target reloads `f380`), and `D_8011ABA4[]` typed as `{u16 count; u8 parts[6];}` with `actor->parts[..].status` removes the raw byte write. Left: the case-1 waypoint address sum order, the speed clamp register (target keeps speed in `v1`, result in `v0`), the compare block and the loop add order (`docs/hard/hard-m7-stagesingle2.md`).
- **st08 `func_801105AC`**: matched (see the commit). Lessons: the last argument chosen by a condition is written as **two calls** (`if (c) f(0, 0x20); else f(0, 0x1F);`, also for the `func_8005C24C` branch of step 5), a bare global that the original reaches through its address register is read through a pointer local (`g = &D_800C1C60` for the tests of step 4, a second pointer `p` for the counter bump).
- **st06 `func_801177D0`** (`src/ovl/st06/flyers_and_routes.c`, 1056 B, homing-boss mover with steps 0..5 on the block at +0x440): NOT matched; left asm. Best valid form: size 1048 against 1056, **score 410-460, 15 differing lines**; five of those are only the jump-table spelling (`j 938` against `j 930`, an 8-byte shift), the real ones are the clamp of the speed `f4C`: the original stores the unclamped quotient first (`sh v0,0x4c(s2)` before the `slti` test) and fills the `bnez` delay slot with the `lhu`-less path, ours copy-propagates the quotient register (`mflo v1` and a `sh` in the delay slot), so the 8 missing bytes are the extra `move v1,v0` and the store scheduled before the compare. A `lo`/`top` local pair gave 460 and the permuter (20 min, 88,000 iterations) no better. Needs a priority nudge that C does not reach. Reusable: `StgTail440` already has `f88`, `f50`, `f04`; `func_80030374` takes `(SVECTOR *, s16 *)` here but `(s16 *, s16 *)` in st1a: declare it locally; the countdown tests are `(s16)cnt < 0` (target `sll`/`bgez`; `cnt & 0x8000` gave `andi`/`beqz`), and the step-4 follow-up bytes `f0D = 6/5` are the byte at +0x0D of the record.
- **Not attempted in this round (time box):** st17 `func_8010DD10` (16 lines: `s2`/`s3` swapped, the argument against the sticky `StgPos` pointer; pointer-init-first gives arg0=`s2`, pointer-last gives the right registers but the prologue order is off by 10 lines: needs a priority nudge), st0c `func_80100168`, st0b `func_8010FC18`, st06 `func_80106B98`, `func_8010E4C4`, st17 `func_80115C24`, st1a `func_8012AE60`, st1d `func_801109A4`, st09 `func_801179AC`, st1a `func_80124158`, st1d `func_80111D78`, st0e `func_8010918C`, st10 `func_80106680`, st17 `func_801121CC`, st0b `func_80117F30`, st1a `func_8011DE9C`. **Common cause recorded for four of them** (st1d `func_801109A4`, st09 `func_801179AC`, st1a `func_80124158`, st0e `func_8010918C`): the object pointer returned by `Nearobj_lookup_id` is copied to `a1`/`a2` right after the `jal` in our output, while the original keeps it in `v0` and copies it to `a0` late. That looks like a prototype question in main (the return type or a side declaration of `Nearobj_lookup_id`); it needs a main change and is not made here.
- **tablecheck: st06 `func_80101A38` via `D_80122744`/`D_80122754` (`text.c:526`), two findings, conservative matches (kept `func_80101A38(TitleCtl *)`):** `Resolver.stores_for` merges every store at offset `0xA4` when the record base is unknown, so the callback slots of `D_80122744`/`D_80122754` are matched to every `0xA4` store in the unit. The title records are stored by `func_8010130C`/`func_80101470` (`TitleFn`, which `func_80101A38` fits); the other records at `0xA4` are `func_80101AF4`'s, which stores `D_80123130` (word 1 `func_80102124`, an `StgHdlRec *` handler). The two findings do not reach `func_80101A38` through an `StgHdlRec` record, so no signature change (mml-reviewer4's decision, m7-swfix4 r2).

## m7-userpath54 (decomp lane, r1): walking on behind the second door

- **Route.** At the merged tip (`ec6f106e`, lane 3's `func_80048A40` in) the second-door route (`door2c.sh`: the SHORT prefix, a teleport to (-256, -1, -5420) heading 2048 at call 6000, `--press pass:9000 CIRCLE,8`) reaches `frames 20000` with all 9 presses down and no `pc_missing`; the player stands at (-256, -1, 6560). `--press pass:12000 UP,600` walks up a ramp to (-256, -193, 8671) where a tutorial message box freezes the player ("Use the X button to jump! ... sometimes grab onto the edge", then "Read instructions again? Yes/No"; the pad reaches the game, CROSS pages slowly, the default Yes loops). The recipe that gets past it is 120 pairs from pass 14000, `RIGHT,4` at +0 and `CROSS,4` at +15, spaced 30 (No, then the pages): the player jumps and grabs the ledge (-96, -233, 8671), pulls up to the upper hall (y = -193, z = 8671, x about -1503..991), then a corridor at (-96, -385, 9951) (x -479..-33; UP is blocked at z = 9951; DOWN descends back to (-33, -1, 6433); CROSS jumps there). Controls are an 8-direction strafe (the heading stays 2048).
- **The stops in order** (the gdb `STOP` line, all `stage=0 entry=2 ... scene=(0,0,2,0) reqmode=0`):
  1. `main:Actor_action_step_ledge` (864 B, the ledge-grab phase step of an actor record, `actor_actions.c`; from `Actor_action_step`+0x118 <- `Actor_mode_step` <- `Player_step_input` <- `func_80015DB4`): **MATCHING** (a permuter find: a `do { ... } while (0)` around the grab test steers the delay slot). STOP pos (-96, -233, 8671).
  2. `main:func_80040178` (172 B): **MATCHING**; starts the fall when the floor drops below the ledge height.
  3. `main:Actor_fall_start` (88 B): **MATCHING**; starts the fall (mode 7, phase 4, +0x74 = +0x75 = 1, animation 0x12). STOP pos (-96, -413, 8721).
  After these three the tutorial route runs on to `frames 22000 / 26000 / 36000 / 40000` with no stop; hand-walked legs (left / right / up, CIRCLE, SQUARE, TRIANGLE, L1, R1, L2, R2, CROSS jumps) found none either.
  4. Three seeded random walks (120 legs of 8-direction holds and buttons, 48,000 frames; the generator and the seeds are in the session scratchpad only) all ended at **`st00:func_8010A68C`** (440 B asm, the per-frame wrapper of an actor slot whose group sits at +0x4E0, the twin of `func_8010226C`; from `func_80017094`+0x87 <- `func_80015DB4`): **MATCHING first try**. STOP pos (-351, -385, 10271) (the player got past z = 9951 by jumping).
  5. `st00:func_8010A844` (388 B, its state-0 set-up, the twin of `func_80102410`; called by the wrapper's handler row `D_8011C178`): 8 lines off after the 45 min box and a 30 min permuter run (197,000 iterations, best score 245: the scheduling of the `lbu` of byte +2, the `addiu` of the argument and the two group stores +0x4F4 / +0x4F8 around the table load; a temporary for the table pointer and a hoisted index were worse or equal), so **FUNCTIONAL** with the test `src/pc/functest/st00_func_8010A844.c` (24,084 checks, 5 literal rows from numbers, 6,000 cases with placements of the record on the descriptor bytes read later and callee effects on `+2`, `+3`, `+0xD`, `+0x1A`, the table word, the pointer entry and the descriptor bytes; 23 flawed models each rejected at least once; wraps: `func_80049448` added to `FUNCTEST_GEN_WRAPS`, `FTG_49448`). 19 hand mutants of the C all killed (below). STOP pos (-351, -385, 10271) again.
- **The stop now: `main:func_80049448`** (40 B, `collide_moji_hud.c`, lane 3's file this round, so recorded, not committed): `s32 func_80049448(u8 *rec) { return func_80049470(rec + 0x14, *(u32 *)(rec + 0x78), rec[1]); }` MATCHES (`tools/diff.py func_80049448`); the patch is `/home/chris/MML1/.team/m7-userpath54-func_80049448.patch`. Caller `st00:func_8010A844`+0x113 <- `st00:func_8010A68C`+0x60 <- `func_80017094` <- `func_80015DB4`. Behind it, `func_80049470` (206 lines of asm, the height probe by position) is the next stop in the same file. STOP: `stage=0 entry=2 pos(-351,-385,10271) rot=2048 scene=(0,0,2,0) reqmode=0`.
- **Mutants of `st00:func_8010A844`** (hand mutations of the C, one at a time, each `pc_functest --only st00_func_8010A844`, `ulimit -v 8 GB`, `timeout 600`): flag bit 4 for 2 (FAIL), group flags 0x2F (FAIL), index byte unsigned (FAIL), descriptor stride 8 in the second lookup (FAIL), third argument 0x60 (FAIL), height << 3 (FAIL), test of byte +3 on the whole byte (FAIL), +0x3C from +0x18 (FAIL), no +0x51E in the first branch (FAIL), +9 = 1 in the second branch (FAIL), animation 0 in the first branch (FAIL), colour 0x4211 (FAIL), +0x78 offset by 4 (FAIL), +0x514 = 1 (FAIL), +0x4F8 not cleared (FAIL), +0x10 not cleared (FAIL), +0x64 not cleared (FAIL), the word +0x20 shifted by 15 (FAIL), func_80036478 on +0x508 (FAIL): 19 of 19 killed.
- **Variants and pokes at the tip.** All 18 named variants reach `frames 40000` (START-L2L1-DOWN and START-R1-LEFTUP also `frames 70000`) with every press down (26, 12, 12, 10, 10, 14, 11, 26, 29, 13, 15, 14, 15, 17, 17, 10, 10, 9). DOOR poke kinds 17 and 18 (`TPN=6000`): `frames 20000`, 8 presses down; state-8 poke (`--state-at pass:9000 8 0`): `frames 20000`; the SPAWN poke ends without a `frames ... reached` line (the known `0x87654321 is not in PS1 RAM` abort). The second-door route: `frames 16000 reached`.
- **Not reached:** `st00:func_801073F0` (152 B) and the door handler's states 3 and 7 (`main:func_8005C150`, `main:Player_post_request`): no run of this task called them.
- **Next:** `main:func_80049448` (the patch above, once `collide_moji_hud.c` is free) and `func_80049470`; then more walking in the new area (the stop was reached by a jump past z = 9951; the random walks show the area beyond it), `st00:func_801073F0`, states 3 and 7.

## m7-userpath55 (decomp lane, r1): the corridor behind the second door, to the stop-free run

The task's cap was six functions; the stops were small chained handlers, so 14 functions were converted (the orchestrator's Addendum 2 ended the task at the 5-hour box). The first part of the task was the three fixes of the userpath54 review (`5a917a31`, `8fd88020`, `725da69e`).

- **Route.** The second-door route (SHORT prefix, teleport to (-256, -1, -5420) heading 2048 at call 6000 of `Game_play_state`, `--press pass:9000 CIRCLE,8`) with `--press pass:12000 UP,600`, the recipe `rc30.txt` (the tutorial box) and `r3.txt`, then a seeded random walk (`r4.txt`: 150 legs of direction holds and buttons from pass 45600, seed 77; scratchpad only). At the final tip it reaches `frames 100000` with all 520 presses down and **no stop** (player (-33, -385, 14543)).
- **The stops in order** (the gdb `STOP` line was `stage=0 entry=2 pos(-351,-385,10271) rot=2048 scene=(0,0,2,0) reqmode=0` for the first group):
  1. `main:func_80049448` (40 B, patched to MATCHING `s32`) and `func_80049470` (764 B, **FUNCTIONAL**, test `func_80049470.c`, 4,566 checks after the r2 fixes): after them no stop at that point.
  2. `st00:func_80113EE0` (76 B), `func_80113F2C` (192 B), `func_80113FEC` (348 B), `func_80114370` (180 B), `func_80114168` (8 B, empty) and `func_80114170` (512 B): the D_8011CAE4 / D_8011CAF0 effect records. All **MATCHING**.
  3. `st00:func_8010A9C8` (800 B; from `func_8010A68C`+0x60), `func_8010AE00` (504 B), `func_8010AFF8` (456 B), `func_8010C294` (200 B), `func_8010C070` (548 B): the per-frame wrapper and the state handlers of the slot whose group sits at +0x4E0. All **MATCHING**.
  4. `st00:func_8010C35C` (628 B; from `func_8010A9C8`+0x188, pos (-2081, -385, 14135)): **FUNCTIONAL** with the test `st00_func_8010C35C` (84,227 checks after the r4 fixes).
- **`func_80049470`: why it is not a match.** cc1 hoists the three inner-loop scratchpad constants (offsets 0x12E, 0x12C, 0xC2) into s6-s8 and spills the mask, where the target reloads `lui; lhu` each time (the original read them as separate extern symbols; separate externs gave 99 differing lines / 744 B, a single `D_1F800000[]` 87 lines / 760 B, `volatile` worse; scratch symbols are forbidden by C5/C8, a project-wide rule). `--nonmatching` is 127 differing lines, 820 vs 764 B. Two findings for the siblings: `*(SVECTOR *)MEMMAP_PTR(SCRATCHPAD(0xC0)) = *pos` reproduces the `lwl/lwr/swl/swr` copy (`Map_probe_floor`, `func_8004920C`, `func_800497CC`, `Map_probe_move_blocked`); the target's tile has no `sll/sra` after the call, so `Map_tile_by_index` evidently returns an int (outside this task's lines).
- **Mutants of `func_80049470`** (r2, after the review): the first test took the process's zero RAM and scratchpad as the baseline of its "nothing else changed" comparison, so a zero store outside the working windows was invisible (the reviewer's zero stores at scratchpad `0x2C`, `0x2F0`, `0x1F00` passed all 4,539 checks; the two batch-2 survivors were those zero stores, `m3` changed them to `0x5A5A5A5A`, which were different mutants, not a flaky run). The test now saves the entry state, builds a nonzero address-dependent baseline outside the windows (every byte of ps1ram and of the scratchpad outside its window), restores the entry state on exit, and has `zero_controls()` (a zero word store after the model and after the C at 13 sites, both runs must report it) besides the XOR ones. 4,566 checks. Replay on the new test: the three zero stores and the same stores of `0x5A5A5A5A`, and the further sites `0x0`, `0x14C`, `0x1FFC` (both values), all fail (4,119 failures each; `0x2F` overlapping the window start 8,477). The saved batches replayed whole: 60 applicable mutants (one of the 54 of the first batch no longer applies (53 applicable) to the file), **58 killed (5 by a crash, counted as killed), 2 equivalent**: `tile <= 0` to `tile < 0` (mode 0 never lists tile 0) and `type < 0x100` to `type <= 0xFF` (the same test).
- **What moved the matches** (for the next person): `func_80113F2C` (permuter, 12 min): the `hi` nibble is read right after `Table_lookup_entry_stage`, `p = &obj->f2C`. `func_80114370`: one `Sound_queue_command_at` call in each arm so that cc1's cross-jumping merges them (the damage word's `0xFFFFFF` is an OT-mask lint false positive, acknowledged per file). `func_80114170`: `func_80052528(PS1_A(obj))` as a **one-argument** call (declared `void func_80052528(s32);`); the extra 0x808080 register was only where the constant was put. `func_8010A9C8`: the box distances `dx`/`dz` computed inside the `Game_stage[0] == 0` block, the state clear (`*(u16 *)&obj->state = 0`) after the switch, and the 6/7/8 effect arm doing its own clear and `goto done` past the tail. `func_8010C294`: a `while (1)` form with the roll hoisted. `func_8010C070`: the two box distances (`dx`, `dz`) computed before the counter, not inside the test.
- **`func_8010C35C`: why FUNCTIONAL.** `tools/diff.py func_8010C35C --nonmatching --unit st00/scene_actors` at the tip: **4 differing lines, score 400** (the first report's "3 lines / score 65" was not reproduced and is withdrawn; the permuter's own scores, best 60, are on its scale, not diff.py's): the original reads the type byte `lbu 2(s1)` before the table word `Stage_class_40_kind_table` where the sum is compared; a local, the index first, the sum first, loop forms, a `kind` variable and about 65 minutes of permuter (best score 60) leave them the other way round. The test is an independent model written from the asm over the windows (record, table, descriptor areas, pool), five recording doubles that also capture, at the callee's entry, the memory the real callee reads (the sound's eight position bytes, the record inputs of both height probes, the bytes `func_80047228` reads), compared with the model's at the same point, and the followed inputs too (r4: the three words of the non-null vector at `+0x78` for both probes; for `func_80047228` the class, the class-selected table's address, its entry word and the descriptor row's first word, over four class tables and null / non-null vector fixtures; 24 flawed models each rejected, 84,227 checks); **68 hand mutants, 66 killed (2 by a crash), 2 equivalent** (the saved batches of r1/r2 were lost with the computer restart, so the set was written again, ~68 single changes covering every condition, constant, mask, shift, case label, store and call of the function; the figure is not comparable with the old 59), and **21 input controls** (a bit of the position, the class byte, the group's type byte, the `+0x78` word or the `+0x2E` halfword toggled around a sound, a probe or the `func_80047228` call and restored: the reviewer's two around the `0xA3` sound and the first probe included), all 21 rejected (one by a crash, the class 0xE0 table address): for each of the classes 0x40, 0x20, 0x60 and 0xE0 the descriptor row's first word, the table entry word and the table address toggled around the `func_80047228` call (12; the reviewer's, the row word of class 0x40, fails 171 checks), each of the three vector words around each probe (6; 745 and 475 failed checks), and three position controls kept from r2 (the other r2 controls of the record bytes were rejected on the r2 test and are not repeated). The two equivalent mutants are `a > 0` on an unsigned amount and `(u16)` stored into an `s16`. One mutant survived the first test: the mask `0xFFFFF` for `0xFFFFFF` (only an amount with a bit in 20..23 alone shows it), so the test now draws single-bit amounts. A hook reading `+0x16` after the first probe showed that the C must read the height before **each** call (the asm reloads it): the C does so through a local.
- **Variants and pokes at the final tip** (`89910661`). All 18 named variants reach `frames 40000` with every press down (26, 12, 12, 10, 10, 14, 11, 26, 29, 13, 15, 14, 15, 17, 17, 10, 10, 9). DOOR poke kinds 17 and 18 (`TPN=6000`): `frames 20000`, 8 presses down; state-8 poke (`--state-at pass:9000 8 0`): `frames 20000`, 8 down; second-door route: `frames 20000`, 9 down; the SPAWN poke ends with the known abort `ps1_to_host: address 0x87654321 is not in PS1 RAM` (unchanged).
- **Not reached:** `st00:func_801073F0` (152 B), the door handler's states 3 and 7 (`main:func_8005C150`, `main:Player_post_request`): no run of this task called them.
- **Next:** more walking in the area past (-33, -385, 14543) with other recipes (the stop-free run only covers the 150 random legs and the tutorial route); `func_80049470`'s match (a way to get separate scratch loads without a symbol); the `func_8010C35C` swap; `st00:func_801073F0`; the door states 3 and 7; the SPAWN poke with a real class byte.

## m7-swfix5 (swfix lane, r1): the `Nearobj_lookup_id` prototype question and the next near-misses

- **`Nearobj_lookup_id` (`u8 *Nearobj_lookup_id(s32 arg)`, `src/main/fog_chase.c`, `include/nearobj.h`): the prototype is not the cause, no `src/main` change made.** The four near-misses st1d `func_801109A4`, st09 `func_801179AC`, st1a `func_80124158` and st0e `func_8010918C` (one routine, four copies: the asm is identical but for the symbol names) keep the returned object pointer in `v0` until a late `move a0,v0` where the swfix4 drafts copied it to `a1`/`a2` right after the `jal`. Tested in the st1d copy: the return type `u8 *` (as is), `s32`, `u32`, `void *`, each with the casts at the four call sites, and a side declaration in the overlay; the score and the listing were identical for all of them (a one-function micro test in the scratchpad gave the same: the declared type of a call result changes nothing once the value is only used as a pointer). The real cause is the **source order**: in the original the flag word edge `(cur ^ prev) & prev` is computed (and the table and flag-word loads scheduled) before the bit number `*p & 0x1F`, so the call result stays hard `v0` until its first use after the bit shift; written as `x = (cur ^ prev) & prev; bit = *p & 0x1F; if (x & ((1U << 31) >> bit))` in every arm, the pointer stays in `v0` and the copy goes to `a0` late. That brought the st1d copy from 6816 to 2150 with no header change.
- **st0b `func_8010FC18`: MATCHING** (`7831cb45`, named in `35f82ecd`). Needed `D_8011B640`/`D_8011B64C` as `u32` arrays, a forward declaration of `Stg_row_prims_emit` with a `(u8 *)` cast (pc-check), and the heading stores (`f44/f46/f48 = heading.* * 0x19 >> 2`) before the `f1C/f20/f24 += (u32)(s32)f4x << 8` adds.
- **st1d `func_801109A4` (1216 B): NOT matched; best valid form 2 differing lines, score 10** (draft: `.team/swfix5-drafts/st1d_func_801109A4_2lines.c`). The remaining difference is one register: the target loads the table byte into `a0` (`lbu a0,0(s0); andi a1,a0,0x1f`), ours uses `a1` for both (`lbu a1; andi a1,a1,0x1f`), i.e. the byte temp is coalesced with `bit`. A restricted permuter run (`PERM_RANDOMIZE` around the four part-2 statements, 30 min, about 97,000 iterations, 1,600 errors) never beat 10. The three siblings (st09 `func_801179AC`, st1a `func_80124158`, st0e `func_8010918C`) are the same routine and were not converted: they only differ by symbol names, so they match exactly when this one does (`port.py` in the scratchpad ports the block; +0x4308, +0x1F084, -0x9A00).
- **st17 `func_8010DD10`: NOT matched; best valid form 4 differing lines, score 138** (draft: `st17_text_8010C36C_dd10_4lines.c`; a 5-line, score-43 form `..._E.c`). The target prologue stores `s0` before `s1` and keeps `arg1` in `s0` with the `StgPos` pointer in `s2`; ours differs only in the order of the prologue saves and the init moves. The permuter reached **35** with an alias local `new_var = arg1` (declared after `i`, assigned after `pt = arg1->pts`, all `arg1` uses renamed); reproducing that by hand (`StgPoints *g`) gives 43 at best, and a brute force of all 720 orders of the six initialising statements (`i`, `g`, `pt`, `sum9`, `sum0`, `sum1`) never went below 43. No priority nudge in C reaches the prologue.
- **st17 `func_80115C24` (1100 B vs 1096): NOT matched, 37 differing lines, score 1385** (draft: `st17_func_80115C24_37lines.c`). The target keeps `D_800C1B6C` addressed through `lui v0`/`lhu`+`lui at`/`sh` pairs (no shared `a1` base) and stores `a3` to `0xAC` late; ours hoists `lui a1,%hi(D_800C1B6C)`/`addiu` once (the address CSE, 4 bytes more) and schedules the `li`/`sb` differently. Plain `D_800C1B6C += ...` spellings do not change it. Permuter (20 min, about 81,000 iterations): best 1070, still not near.
- **st1a `func_8012AE60` (49 lines, score 2160 by hand; permuter 30 min best 955): NOT matched** (draft: `st1a_func_8012AE60_49lines_frame70.c`). Frame `-0x70` against the original's `-0x20` (our temporaries for the four vertex copies are kept alive across the calls) and the store order of `u3`/`v3`.
- **st0b `func_80117F30` (1172 B vs 1228, 95 lines, score 4828): NOT matched** (draft: `st0b_func_80117F30_95lines.c`, needs `#include "psyq/libgpu.h"` and a `StgDB88` struct, and the display-buffer pointer as the scalar `extern u32 D_80098934` (not an array element) to avoid a hoisted `lui/addiu` address CSE). Not worth more time: 56 bytes short means a whole block is spelled differently.
- **Not attempted (time box):** st06 `func_8010E4C4`, st0c `func_80100168`, st06 `func_80106B98`, st1a `func_8011DE9C`, st1d `func_80111D78`, st10 `func_80106680`, st17 `func_801121CC`, and the three st1d siblings above.
- Checks used throughout: the permuter needs `PERM_RANDOMIZE` markers inserted into `base.c` after import (`permute.sh` fails on them in the source); `tools/permute.sh F --unit U --prepare` then edit `base.c` then run `permuter.py` by hand.

## m7-swfix6 (swfix lane, r1): the seven near-misses of swfix5 and the st1d family

None of the eight converted; all stay `INCLUDE_ASM`. Each got about 45 min by hand plus a 15-30 min permuter run (drafts and patches against `a8e80f88`: `.team/swfix6-drafts/`). Scores are from `tools/diff.py`.

- **st06 `func_8010E4C4`** (the six-case zenny/stock-up handler): best valid form 15 differing lines, **score 120**. Only the shared tail of the six `Game_project_total_0..4C` cases differs: the target holds the address in `v0` and the loaded value in `v1` (`lw v1,0(v0); addu v1,v1,a3; sw v1,0(v0)`), ours the reverse (the cross-jumped tail is identical in every case, so it is one allocation priority: the sum/value pseudo outranks the address). Tried: operand order of the add, a pointer local, a value local (`val = *cnt`, 51 lines), `+=`, negated forms, the store after the call (size +68), and a 20 min permuter run (nothing under 120).
- **st1d `func_801109A4`** (family: st09 `func_801179AC`, st1a `func_80124158`, st0e `func_8010918C`): still **score 10, 2 lines**. Fresh angles this round, all worse: a block-local byte `c` (`s32`/`u32`/`u8`) before the `& 0x1F` (46 lines, 1325), the byte read before/after the edge test (2065), declaration order; a further 30 min permuter run (`-j 6`, 23,000 iterations) found nothing under 10. The family is not ported.
- **st10 `func_80106680`** (1328 B): structure matches (the duplicated call arms, the byte accesses), size 1312 against 1328, **149 lines, score 2009** (from 7994). The target keeps the raw `Bearing_step_yaw` result in `s0` and a copy in `s5`, the argument record in `s2` (ours `s1`) and the angle sum in `a2`. The permuter reached 1815 only by reading an uninitialised `hit`: not adopted.
- **st17 `func_801121CC`** (1404 B): size 1396, **score 5350** (from 9990). The target moves `arg1` from `a1` to `a3` because the constant `0x10` takes `a1`; every form that frees `a1` (`arg1->fE - arg1->f4`) shifts the whole function (5905). Permuter 30 min best 3755 (not honest: it duplicates stores).
- **st1d `func_80111D78`**: **score 3355** (75 lines; with a `row` pointer 3953); list pointer `s5` against `s6`, and the `i`/`row` induction variable eliminated against kept. Permuter 30 min best 2945, not adopted.
- **st1a `func_8011DE9C`**: **score 3285** (permuter 2755): the `±0x40` reassociation and the scheduling of the table `lh`.
- **st06 `func_80106B98`**: **score 2906** (permuter 2820): `pl`/`rec` land in `s0`/`s2` swapped (declaration order does not move them: all six orders give 2906 or 2954).
- **st0c `func_80100168`**: **score 2265** (115 lines; permuter 2585 worse): register choice and scheduling.
- Lessons: (1) a replacement script must be scoped to one function (a unit-wide `arg0->f330` replace damaged the next functions); (2) a goto-shared tail changes the size (e4c4: 5725); (3) the permuter's best on `func_80106680` came from an uninitialised local: check every output for reads before writes.

## m7-swfix7 (swfix lane, r1)

Written up in `docs/hard/hard-m7-swfix7.md` (this file is at the 512 KB cap of `tools/check_hygiene.py`).

## m7-swfix8 (swfix lane, r1)

Written up in `docs/hard/hard-m7-swfix8.md` (same cap).

## m7-swfix9 (swfix lane, r1)

Written up in `docs/hard/hard-m7-swfix9.md` (same cap).

## m7-card-t9zr (lane 3, r1): the debris spawner

- **`Stage_idx_debris`** (MATCHING since m7-lane6big16: the angle written `i * step` in the loop, the shift counts through `PS1_SHIFT_COUNT` without a local; docs/hard/hard-m7-lane6big16.md) (`src/main/camera.c`, 804 B, FUNCTIONAL with `src/pc/functest/Stage_idx_debris.c`): NOT matched in the time box. Best form: **7 differing lines, 808 bytes against 804** (score 425); without the masks of the two shift counts (`& 31`: `n - 1` is -1 for n = 0 and the C shift is undefined there, so the FUNCTIONAL form has to mask; the hardware masks) it is 800 bytes with **5 differing lines (score 225)**. All five are one thing: cc1 sets the angle register (`s5`) to 0 **before** the loop's entry test (`beqz` on the count) and fills the first test's delay slot with it; the original sets it **after** the test (the counter's clearing is in the delay slot, then the angle's), and for the second burst leaves the delay slot of the first test empty (a `nop`) where cc1 puts the angle's clearing. Tried: `ang = 0` before the `for`, inside the `for` header, `i = 0; ang = 0; for (; ...)`, a separate angle variable for the second burst (`ang2`), `s32` against `u32` for the angle and counters, `ang += step` in the increment clause, an explicit `if (n != 0 && cnt != 0)` with `do { } while (++i < cnt)` (worse: 46 lines, 808 B), and a 10-minute permuter run (40,553 iterations, best score 280 against the plain C's 225). Untried: a `volatile` or memory-held angle (changes the registers too much), the loop as a goto form.
- **`func_80037CD8`** (MATCHING) carries a device: an unused `u8 pad[8]` local gives the frame of 0x20 the original has (the original's own locals for the scheduling were not recoverable); the comment above it says so. `func_80037818` first looked FUNCTIONAL (registers only, the masked record number in `a0` against `a2`) until the third argument of `Stage_idx_debris` was found in the asm: the record goes on in `a2`.

## m7-card-t9zs (lane 3, r1): the stage object's state handler

- **st05 `func_8011B534`** (`src/ovl/st05/stage_objects.c`, 956 B, FUNCTIONAL with `src/pc/functest/st05_func_8011B534.c`): NOT matched in the time box (about 40 min by hand and two permuter runs, 20 and 25 min, 48,000 iterations in the first). Best valid forms: **14 differing lines, size 956 B (score 265; `u16 ang`, `s16 turn`)**, 16 lines (score 140) with `s32 ang`; with a temporary for the `-1` store (`mix = -1; *(s8 *)(e + 0xEF) = mix;`) the true branch of case 1 is down to **register names only** (5 lines: `li v1,-1; sb v1` and `lhu v1; addiu v0; subu v0,v1,v0` against the target's `v0`/`v1`/`subu v0,v0,v1`; 17 lines counting the relocation markers, score 90). What is the same in every form: the frame, the prologue, case 0's blend (the counter's `sh` before the `f56` store: the increment must **follow** the `f56` store in the C, or cc1 keeps a dead 8-byte slot and the frame grows), cases 2 and 3, and all of case 1 except its `hit & 1` branch. The one difference: the target runs `li v0,-1; sb v0,0x52f; lhu v0,0x56; addiu v1,a0,-0x1000; subu v0,v0,v1` (the load after the store, its delay slot filled by the `addiu`), cc1's scheduler hoists the `lhu` above the `li`/`sb` (or, with a `do { } while (0)` between the store and the expression, puts the `addiu` first). Tried without effect: the source order of the store and the expression, `volatile s8` for the store, `(u8 *)obj + 0x56` and `*(u16 *)&obj->f56` for the load, one temporary for the load, for `ang - 0x1000` or for the sum, `+ 0x1000` / `- 0x1000` / `| 0xF000` spellings, `s32`, `u16` and `s16` for `ang` and `turn`, `turn` as `s16` against `s32`. The permuter's best (score 80) are tricks: an `obj++; obj--;` pair, or the `mix = -1` temporary above. Untried: the two stores as one halfword-wide write, a `goto` form of the `if`.

## m7-userpath56 (decomp lane, r1): walking past (-33, -385, 14543), the chain of the +0x4E0 slot

Six functions (the cap), all **MATCHING**, all state handlers of the actor slot whose group sits at +0x4E0 (`D_8011C184[obj->f09]`, dispatched by `func_8010A9C8`). No run reached `st00:func_801073F0` (152 B) or the door handler's states 3 and 7 (`main:func_8005C150`, `main:Player_post_request`).

- **Tooling (scratchpad only, not in the repo).** The route scripts of userpath55 were lost with the session, so they were rebuilt: a gdb driver (`drv.py`, run through `game_run.py --program`) that teleports to (-256, -1, -5420) heading 2048 at the 6000th call of `Game_play_state`, sets god mode, and reads the state at `STOP`; a press-file generator (`gen.py SEED LEGS LASTPASS PROFILE`: random walk legs of `UP`/`LEFT`/`RIGHT`/`CIRCLE` jumps, profile `mix` or `jump`); a batch runner (5 runs at a time, `MML_PC_MISSING=abort`). The second-door route reproduced the known result before any change.
- **The walk.** 38 seeds: 1-30 profile `mix` (150 legs, last press at pass 3400, 70,000 frames), 31-38 profile `jump` (220 legs, 100,000 frames). Ends at the tip `fe4de3f7`: 37 of 38 run to the frame limit with no stop (the positions end between x = -6351 and 5599, y = -1 .. -577, z = 6433 .. 14543; none goes beyond the z = 14543 of seed 1); seed 26 stops at `st00:func_801164A8` (432 B, `ruin_objects.c`, from `Actor_step_pool_E0` <- `func_80015DB4`; `stage=0 entry=2 pos(-5970,-577,11966) rot=1584 scene=(0,0,2,0) calls=47892 sig=SIGABRT`). The user route (`.team/user-route-20261018.txt`, 172 presses) alone ends at `frames 6000`, still in the first area; with four random walks added (50,000 frames, 583 to 633 presses down) none stops and none leaves the first area (pos z -12255 .. -5853).
- **The stops in order** (each reached by a random-walk seed, gdb `STOP` line after the previous commit):
  1. `func_8010B4B0` (536 B; seed 4, pos (-2081, -385, 11417) after it: `func_8010B6C8`), 2. `func_8010B6C8` (516 B), 3. `func_8010BED4` (412 B), 4. `func_8010AD08` (248 B), 5. `func_8010B1C0` (752 B), 6. `func_8010BDF0` (228 B; after it seed 26 reaches `func_801164A8`, seeds 4, 12, 18, 25 run on to 70,000 frames).
- **What moved the matches.** `func_8010BED4`: evaluate `Contact_move_actor(...) & 0x1000` into a local before `obj->f46 += obj->f4E`; a hoisted `PL_WORK *pl = (PL_WORK *)D_800B51B0;` declared after `g` reproduces the early `lui/addiu`. `func_8010AD08`: an `s16 count` (no unused local) reserves the 8 bytes of frame the original has, and the shared "leave" path is a `goto` into the nested block. `func_8010B6C8`: the compare is `y >= limit`, not `limit <= y` (the other direction changes the `slt` operands). `func_8010B1C0`: the `StgPos` struct copy gives the `lwl/lwr` pair of the original. The lint's `0xFFFFFF` (the damage word's low 24 bits, not an OT link) is acknowledged per file in `config/pc_lint_acknowledged.yaml` (4 sites in `scene_actors.c`).
- **The SPAWN poke.** At the 6000th call of `Game_play_state` a pool slot is taken with `func_80031734()` and filled with kind byte `p[0] = 1`, `p[2] = 2`, `p[3] = F03`. With no class byte it dies at `ps1_to_host: address 0x87654321` (the `ENTRY_NOT_FOUND_TRAP` of `func_8002FA38`: no entry in the stage's table at 0x8016C000 for class `func_8002FE74(rec[1])` and kind `rec[2]`). **The real class byte** is read from that table: the dump (`DUMPTAB`) lists 49 entries; the only one with kind 2 is (class 64, kind 2, form 0), so `p[1] = 64`. This is an honest game state because the pair (class, kind) is one the loaded stage's own table declares, so the record is what the stage's spawner would build for that entry; only the moment is chosen by the poke. Result: `frames 40000`, no stop, all 8 presses down (`F03 = 1` with the class 64 dies at the same trap: the entry's third byte is 0, so form 1 matches no entry and is not a real state). Without the class byte: the trap (as in userpath55).
- **Variants and pokes at the tip.** All 18 named variants reach `frames 40000` (START-L2L1-DOWN and START-R1-LEFTUP `frames 70000`) with every press down (26, 12, 12, 10, 10, 14, 11, 26, 29, 13, 15, 14, 15, 17, 17, 10, 10, 9) and no `pc_missing`. DOOR poke kinds 17 and 18 (`TPN=6000`, hit at call 6001, `st00:func_80112568` record gate): `frames 20000`, 8 presses down. State-8 poke (`--state-at pass:9000 8 0`): `frames 20000`. Second-door route: `frames 20000`, 9 presses down.
- **Not reached:** `st00:func_801073F0` (152 B); `main:func_8005C150` and `main:Player_post_request` (door states 3 and 7).
- **Stop recorded, not converted:** `st00:func_801164A8` (432 B asm, `src/ovl/st00/ruin_objects.c:2780`), seed 26 (press file `w26.txt` of the scratchpad, regenerate with `gen.py 26 150 3400 mix`).
- **Next:** `st00:func_801164A8` (432 B); more walking past z = 14543 (seeds 4, 12, 18, 25 are stop-free to 70,000 frames); a route that reaches `func_801073F0` and the door states 3/7 is still unknown: walk the area with the `jump` profile and a longer last pass.

## m7-userpath57 (decomp lane, r1): seed 26's stop, the interactive-object handler's states 2 and 7, the user route's next stop

Six functions, all **MATCHING** (no FUNCTIONAL one, so no mutant table), plus the five fixes of the userpath56 review (`1b40f52c`, `ec560990`, `f4a1b8c5`, `22f22bf2`, `6562eb7e`) done first.

- **Tooling (kept this time, local, not committed): `/home/chris/MML1/.team/userpath-tools/`** (README of six lines): the gdb driver `drv.py` and its wrapper `wrap.sh` (teleport at call TPN of `Game_play_state`, god mode, `F6` samples, the `STOP` line, and two new hooks: `WATCH=sym[,sym]` logs the calls of an overlay function with the record, `WATCHCHG` the state changes of a record, `SELNEAR=D` binds the player's selection word `PL_WORK.f184` to a state-2 record of `func_80106B10` when the player is within D units of it, `SELPOKE`/`SELREC` bind it once), the press-file generator `gen.py`, `batch.sh`, `run.sh`, `short.sh`, `pokes.sh` and `var.sh` (the 18 named variants, recovered from an old session's transcript). Seed 26 is `gen.py 26 150 12700 mix` (the third argument is the first pass; 3400 is the start used for the user-route walks `u1..u4`): it reproduced the userpath56 stop at the tip `58cb889a`, `st00:func_801164A8` (`calls=47892`).
- **The stops in order, gdb `STOP` line after each commit.** `func_801164A8` (432 B, `ruin_objects.c`; the tipping-over state after `func_801161D4`'s hit turn: matrix at +0x18 rebuilt every pass, three effects at the end; an unused `s32 pad[8]` reserves the 0x20 bytes of frame the original has, `(d * 0x10) * d` gives the operand order) -> `func_80116658` (52 B, countdown state) -> `func_8011668C` (196 B, spawns one kind-5 effect 100 units back along the heading, f08 = 9) -> seed 26 **stop-free** (`frames 70000`, all 481 presses down, pos (-5087, -385, 13279)).
- **The walk.** Seed 26 with 450 legs to 200,000 frames, and the `jump` seeds 41-48 (400 legs, 150,000-200,000 frames): all stop-free, every press down (1,139 to 1,363); end positions inside the two areas known (x -6307..5599, z -5409..13279); the walk alone reaches nothing new.
- **`func_801073F0` and the door handler's state 7.** The record behind both is the handler `func_80106B10` of an interactive stage object: two such records stand in the second area (`0x9f108` at (-6912, -577, 13120), `0x9f4c8` at (-6912, -577, 11968)); both sit in state 2 until the player's selection word `PL_WORK.f184` holds the record's address, which some code in main's asm writes (I did not locate the writer: several main functions reference +0x184); no random walk selected one. **Poke (a hand-made state, recorded as such):** `SELPOKE` writes the record's address into `f184` at the first call after the teleport (`SELREC=0x9f108`): the handler goes 2 -> 3 -> ... -> 7 -> 8 at once and calls `func_801073F0` (stop 152 B). `SELNEAR=700` on seed 26 does the same only when the walk really passes within 700 units of a record (it stopped at calls=50751, pos (-6228, -577, 12597)), a state close to what the game reaches (the player next to an interactive object, selected; the binding itself is still set by hand); it stopped at `main:func_8005C150` (200 B, state 7 of record `0x9f4c8`, whose byte +0xD has bit 0x80). Both conversions are MATCHING: `func_801073F0` (the same body as st09's `func_8010AA1C`), `func_8005C150` (**the mode parameter is a `u32`**: with `s32` the switch gets a range test, 212 B instead of 200). `Player_post_request` is C already (`island_map_debug.c`) and ran in state 7 of record `0x9f108` (f0D = 2, f0C = 64) with no stop. Converting `func_801073F0` made `func_80106B10`'s functest wrap a C function: `st00::func_801073F0` moved from `FUNCTEST_FIXED/GEN_WRAPS` to `FUNCTEST_OVL_DOUBLES` (`configure_pc.py`, `wraps.c` `FTG_DR`), the test still passes (138,153 checks). After the two: SELPOKE and SELNEAR runs are stop-free (`frames 20000` / `70000`).
- **The user route's next stop.** The user route (`user-route-20261018.txt`, 172 presses) with a seeded walk after it (`gen.py 4 150 3400 mix`, `u4.txt`, 50,000 frames) stops at `st00:St00_step_shrink_y_scale_to_zero` (64 B, state after `func_80115D38`; `stage=0 entry=1 pos(-3312,-1,-4832) rot=1708 scene=(0,1,7,0) calls=8710`: the first area, the player near the record that arms it); walks 1-3 are stop-free. MATCHING (`f0B` countdown, the halfword at +0x20 follows `f0B << 8`; `f0B` is reread, formlint figures in the comment). After it the run stops at **`st00:func_80105DEC`** (576 B asm, `leaping_actors.c:321`, a file that is not this lane's: recorded, not converted; `calls=8711`, pos (-3339, -1, -4848), same press files).
- **Variants and pokes at the final tip.** All 18 named variants: `frames 40000` (START-L2L1-DOWN and START-R1-LEFTUP 70,000), every press down (26, 12, 12, 10, 10, 14, 11, 26, 29, 13, 15, 14, 15, 17, 17, 10, 10, 9), no `pc_missing`. DOOR poke kinds 17 and 18 (`TPN=6000`): `frames 20000`, 8 presses down; state-8 poke: `frames 20000`; second-door route: `frames 20000`, 9 down; SPAWN with class byte 64: `frames 40000`; without it and with `F03 = 1`: the known `0x87654321` abort. User route alone: `frames 6000`, 172 presses down.
- **What moved the matches.** `func_801164A8`: `(d * 0x10) * d`, an unused `s32 pad[8]`. `func_8005C150`: `u32 mode`. `func_801073F0`: the st09 twin's body. The rest are the plain forms.
- **Not reached:** nothing of the original list is left: `func_801073F0`, `func_8005C150` and (already C) `Player_post_request` have run.
- **Stop recorded, not converted:** `st00:func_80105DEC` (576 B, `src/ovl/st00/leaping_actors.c:321`), user route + `u4.txt`.
- **Next:** `func_80105DEC` (after the swarm's `leaping_actors.c` merge settles); more user-route walks (`u5..`) past it; the states of the two interactive records beyond 8 with a real selection (a route that stands next to one and presses CROSS facing it).
- **st05 `func_8010301C`** (MATCHING since m7-swfix15: each state counts the state up itself, no shared `goto`; docs/hard/hard-m7-swfix15.md) (`src/ovl/st05/title_intro_raid_scenes.c`, 644 B, FUNCTIONAL, `src/pc/functest/st05_func_8010301C.c`; m7-card-t9zt): not matched (40 min, permuter, 700 order variants). Best: **8 lines, 644 B** (`extern u16 D_800C0F96[]`, as st17/st1a): only the order of the three fixed-point loads in two of the three save-position blocks. The three blocks (states 1, 3, 4) have an identical tail; at the natural order cc1 cross-jumps them (524 B), and every order that keeps them apart moves the loads. Untried: a shared inline helper.
t9zu: docs/hard/hard-m7-card-t9zu.md
t9zv: docs/hard/hard-m7-card-t9zv.md
t9zw: docs/hard/hard-m7-card-t9zw.md
t9zx: docs/hard/hard-m7-card-t9zx.md

## m7-userpath58 (decomp lane, r1)

Hard.md is at its size limit: the section is in `docs/hard/hard-m7-userpath58.md`.

## m7-userpath59 (decomp lane, r1)

Hard.md is at its size limit: the section is in `docs/hard/hard-m7-userpath59.md`.

## m7-userpath60 (decomp lane, r1)

Hard.md is at its size limit: the section is in `docs/hard/hard-m7-userpath60.md`.

## m7-userpath61 (decomp lane, r1)

Hard.md is at its size limit: the section is in `docs/hard/hard-m7-userpath61.md`.

## m7-swfix10 (swfix lane, r1)

Written up in `docs/hard/hard-m7-swfix10.md` (same cap).

## m7-swfix11 (swfix lane, r1)

Written up in `docs/hard/hard-m7-swfix11.md` (same cap).

## m7-swfix12 (swfix lane, r1)

Written up in `docs/hard/hard-m7-swfix12.md` (same cap).

## m7-swfix13 (swfix lane, r1)

Written up in `docs/hard/hard-m7-swfix13.md` (same cap).

## m7-swfix14 (swfix lane, r1)

Written up in `docs/hard/hard-m7-swfix14.md` (same cap).

## m7-swfix15 (swfix lane, r1)

Written up in `docs/hard/hard-m7-swfix15.md` (same cap).

## m7-swfix16 (swfix lane, r1)

Written up in `docs/hard/hard-m7-swfix16.md` (same cap).

## m7-decomp62 (decomp lane, r1)

Written up in `docs/hard/hard-m7-decomp62.md`.

## m7-sweep63 (decomp lane, r1)

Written up in `docs/hard/hard-m7-sweep63.md`.

## m7-farmhits1 (farmhits lane, r1)

Written up in `docs/hard/hard-m7-farmhits1.md`.

## m7-sweep64 (decomp lane, r1)

Written up in `docs/hard/hard-m7-sweep64.md`.

## m7-sweep65 (decomp lane, r1)

Written up in `docs/hard/hard-m7-sweep65.md`.

## m7-swfix18 (swfix lane, r1)

Written up in `docs/hard/hard-m7-swfix18.md` (same cap).

## m7-swfix19 (swfix lane, r1)

Written up in `docs/hard/hard-m7-swfix19.md` (same cap), with the `-G0` measurement of `pool_bearing.c`.

## m7-swfix20 (swfix lane, r1)

Written up in `docs/hard/hard-m7-swfix20.md`, with the 11-line form of `Moji_start_slot_message` and `Offset_rotate_y`'s `s16` match that needs one `src/ovl/st04` line.

## m7-swfix21 (swfix lane, r1)

Written up in `docs/hard/hard-m7-swfix21.md`, with three lessons (`++` steps, base-first addresses, the conditional abs) and the
forms that bring `Sce_flag_set` (14 lines), `func_8001B33C` (6), `Title_toggle_stage` (6) and `func_80019210` (15) closer.

## m7-swfix22 (swfix lane, r1)

Written up in `docs/hard/hard-m7-swfix22.md`, with the per-arm call form that cc1 cross-jumps (three text-request functions, and
`Moji_draw_E3_scenario_text_request`'s device measured away) and `Sce_flag_set`'s match that holds the constant 0x80 in a local.

## m7-swfix23 (swfix lane, r1)

Written up in `docs/hard/hard-m7-swfix23.md`: twelve main functions MATCHING (the record reached as `T[i].field` or through its symbol, a
`switch` for an if-chain, signed byte loads, a pointer in the scope that uses it), four closer, `Sce_flag_set` left FUNCTIONAL, and the typed-pool lead for
`func_8002E7A8` (it matches with the pools as record arrays and the counters as `[]`, a ruling and struct work).

## m7-swfix24 (swfix lane, r1)

Written up in `docs/hard/hard-m7-swfix24.md`: `Hud_row_take` and `Actor_texture_select_cells` MATCHING (a row view as a union member; the scalings as
statements), `Actor_texture_apply_uv_offset` from 78 to 3 lines (the word index written at each access) and `func_80017B24` from 61 to 21 (the buffer
byte re-read per store), and the figures of the nine tried that stay FUNCTIONAL.

## m7-swfix25 (swfix lane, r1)

Written up in `docs/hard/hard-m7-swfix25.md`: `Actor_texture_apply_uv_offset` MATCHING (the dead header word as the inner loop counter, the user's ruling of
2026-10-24) and `Card_free_blocks` (was `func_80064C08`) MATCHING with the patterns as string literals in the file's own `.sdata` (a
split of main's `.sdata`, measured: byte-identical, census 4,855 -> 4,853), `Card_choose_card` (was `func_80066764`) MATCHING (the choice as a `switch` on an `s16` local),
`func_8001E968` from 48 to 20 lines (class 0xE0 in its own case), the `.sbss` lead for `func_80037440`, and the recheck of
`func_8002CB18`'s permuter hits under that ruling (no reuse among them).

## m7-swfix28 (swfix lane, r1)

Written up in `docs/hard/hard-m7-swfix28.md`: `func_80019C20` without the dead store (`table` assigned, then read), the `-G0` block for
`func_800598C8` measured and not cut (the function reads four globals through `$gp`), its byte read as byte 1 of the answer word (46 ->
24 lines) and a sched1 lead for the s3/s0 slot that is left.

## m7-swfix27 (swfix lane, r1)

Written up in `docs/hard/hard-m7-swfix27.md`: `Stage_request_stage` / `Stage_request_entry` as `u8` scalars (the `-G32` units keep `u8 []`), the formlint
findings that exposed in eight overlay functions, `func_80019C20` MATCHING, an inlined-helper lead for `func_8002D320` (its 0x10
frame), the figures of `func_8001E968` and `func_800598C8` (a per-access byte that needs the `-G` question), and the pool measured.

## m7-swfix26 (swfix lane, r1)

Written up in `docs/hard/hard-m7-swfix26.md`: the 27 formlint findings of `Hud_row_take`'s overlay callers, `Music_start_area_sequence` MATCHING (with
`func_8001A008`'s command number as a `u16`) and `func_8002DC84` MATCHING (one pointer and one temporary that move on), and the figures
of `func_80019C20` (12 lines with scalar request bytes, a question), `func_8001E968` (score 0 only through `do { } while (0)`) and
`func_8002D320` (44 -> 29).

## m7-farmhits3 (farmhits lane, r1)

Written up in `docs/hard/hard-m7-farmhits3.md`.

## m7-lane4a (lane 4, r1)

Written up in `docs/hard/hard-m7-lane4a.md`.

## m7-lane4b (lane 4, r1)

Written up in `docs/hard/hard-m7-lane4b.md`.

## m7-lane4c (lane 4, r1)

Written up in `docs/hard/hard-m7-lane4c.md`.

## m7-lane4d (lane 4, r1)

Written up in `docs/hard/hard-m7-lane4d.md`.
## m7-lane4e (lane 4, r1)

Written up in `docs/hard/hard-m7-lane4e.md`.

## m7-lane4f (lane 4, r1)

Written up in `docs/hard/hard-m7-lane4f.md`.

## m7-farmperm3 (farmhits lane, r1)

Written up in `docs/hard/hard-m7-farmperm3.md`.

## m7-farmperm4 (farmhits lane, r1)

Written up in `docs/hard/hard-m7-farmperm4.md`.

## m7-farmhits5 (farmhits lane, r1)
Written up in `docs/hard/hard-m7-farmhits5.md`.

## m7-farmhits6 (farmhits lane, r1)
Written up in `docs/hard/hard-m7-farmhits6.md`.

## m7-lane6big1 (lane 6, r1), m7-lane6big2 (r1) and later lane 6 rounds (to m7-lane6big7)

Written up in `docs/hard/hard-m7-lane6.md`.

## m7-lane4g (lane 4, r1)

Written up in `docs/hard/hard-m7-lane4g.md`.

## m7-lane4h (lane 4, r1)

Written up in `docs/hard/hard-m7-lane4h.md`.

## m7-farmhits7 (farmhits lane, r1)
Written up in `docs/hard/hard-m7-farmhits7.md`.

## m7-farmhits8 (farmhits lane, r1)
Written up in `docs/hard/hard-m7-farmhits8.md`.

## m7-lane4i (lane 4, r1)

Written up in `docs/hard/hard-m7-lane4i.md`.

## m7-lane4j (lane 4, r1)

Written up in `docs/hard/hard-m7-lane4j.md`.

## m7-lane4k (lane 4, r1)

Written up in `docs/hard/hard-m7-lane4k.md`.

## m7-lane4l (lane 4, r1)

Written up in `docs/hard/hard-m7-lane4l.md`.

## m7-devsweep1 (lane 4, r1)

Written up in `docs/hard/hard-m7-devsweep1.md`.

## m7-devsweep2 (lane 4, r1)

Written up in `docs/hard/hard-m7-devsweep2.md`.

## m7-devsweep3 (lane 4, r1)

Written up in `docs/hard/hard-m7-devsweep3.md`.

## m7-ovlbig2 (lane 6, r1)

All four mandatory large overlay controllers are FUNCTIONAL with independent assembly-model functests and killed hand mutants. Figures, scope and coverage: [hard-m7-ovlbig2.md](hard/hard-m7-ovlbig2.md). No MATCHING promotion or stretch conversion is claimed.

## m7-ovlbig3 (lane 6, r1)

Four unclaimed large overlay controllers are FUNCTIONAL with independent assembly-model tests and killed hand mutants; st1d and st14 were skipped under the overlap guard. Figures, historical attempts and coverage: [hard-m7-ovlbig3.md](hard/hard-m7-ovlbig3.md). Proposed names are recorded in `docs/naming.md`.

## m7-sweep2hits1 (decomp, r1)

All three score-zero leads stay FUNCTIONAL. Scores below are local PS1 diff scores except where marked as sweep scores.

| Function | Result of the retry |
| --- | --- |
| `func_800177F8` | Both score-zero seeds read a pointer alias captured before the loop while advancing `first`. The assembly loads `0(a0)` on each iteration and advances `a0` in the back-edge delay slot. If word 0 matches and word 1 differs, the alias reads word 0 on iteration 1. The current linked loop is 40/40 B with 3 differing lines (210). A local load and an early-return operand reorder both scored 210. A typed cursor scored 220, a `do` loop with the postincrement in the load scored 315–495, and a `break` plus result flag scored 1280. |
| `Bearing_turn_quadrant` | The current C already uses `(quadrants & 0xFFFF) == 0` with the shared `s32` parameter. The linked form is 308/308 B with 5 differing lines (25) from exchanging `s1` and `s2`. A `u16` local or cast and an inverted branch still scored 25. Selecting arguments ahead of a single bearing call scored 61. A full-width signed copy before the call reached zero in the by-name comparison, including with `const`. Moving that copy below the call restored the five differences. The copy serves only register allocation and has no applicable device ruling. |
| `Moji_cmd_call_selected` | The sweep's score-zero address cast narrows a native pointer to 32 bits. The assembly indexes the PS1 slot from +0x4C with unchecked depth. The typed `stack2[depth]` form would go out of bounds on depths 8, 9 and 29 covered by the fixture. It also had 4 differing lines (170, 116/112 B). A typed store guarded by a bounds check with the existing PS1-layout fallback had 16 differing lines (1650, 124/112 B). The existing PS1-layout store had 11 differing lines (520, 120/112 B) in the linked comparison and scored 510 by name. |

The three optional main near misses also stay FUNCTIONAL. `func_800177CC` (sweep score 5) used an uninitialized pointer assignment. Defined pointer-loop and inclusive-loop forms scored 265 and 430 against the current 105. `func_800177E0` (sweep score 10) read and dereferenced an uninitialized pointer. Defined loop alternatives had 4 or 6 differing lines and grew from 28 B to 32 or 36 B against the 24 B target. `Bearing_step_toward_angle` (sweep score 25) changed the third parameter from `s32` to `long long`. The defined unsigned-difference form tied the current 8 differing lines (105, 112/112 B). A bounded conditional had 16 differing lines (108/112 B). The optional st00 lead was left outside this pass.

## m7-sweep3hits1 (lane 3, r1)

Sweep3's (2026-11-21) score-0 leads. All three stay FUNCTIONAL: st17 `St17_init_random_drift_motion`'s r1 FAKEMATCH was taken back
in m7-sweep3hits1fix r1 (row below). Scores are local `tools/diff.py --nonmatching` scores.

| Function | Result of the retry |
| --- | --- |
| `Stg_track_place_record` (st05 `stage_objects.c`, st08 `walkers_and_painter.c` copy) | Every score-0 seed is a refused device: st05 #2 and #5 and st08 #2 add a struct self-assignment (`((StgMotionArr *)rec)->fix = ...->fix` or `->pos = ->pos`, devicelint D2, no FAKEMATCH class), st05 #3 adds `rec++; rec--;` (cancelling operations). The device only makes cc1 forget the two stored words, so each arm reloads f1C and f24 (target 396 B; the plain body 388 B, 23 lines, 910 in both st05 and st08). Measured plain forms: a `switch` on fD8 (38 lines, 412 B, 2095), the initial stores through `StgMotionArr.fix.values` (910, no change), the arms through an `s32 *fix` local (31 lines, 400 B, 1446), the test on `sub->dir` (910), the two initial stores swapped (27 lines, 985). None reloads both words. |
| `Hud_draw_sprite_coloured` (main 0x8005D39C) | The score-0 seed adds `x1++; x1--;` (cancelling operations, no FAKEMATCH class) on top of the body's existing devices: the D16 word stores over r0..code and u0/v0/clut (no allowed macro, docs/hard/hard-m7-frc3.md) and the carry temp `page`. The current body is 43 lines, 296 vs 292 B (1020). No form tried: the D16 stores keep it FUNCTIONAL whatever the scheduling. |
| `St17_init_random_drift_motion` (st17 0x80111AB8) | Sweep3's score-0 seed narrows the `rand()` draw to `s16`. The asm keeps the full return word (`move a0,v0` after the call, a second copy to a1 for the f03 2 arm, only `andi`/`srl` on it: no halfword load, 16-bit mask or sign extension), so the narrow type is a codegen device outside the FAKEMATCH classes (review m7-sweep3hits1 r1 P2; ruling in m7-stagesingle3 r5). Word-width forms with the permitted devices only (m7-sweep3hits1fix r1, ~30 min): `u32`/`unsigned long`/`s32` with `(u32)` uses, a `(u32)rand()` cast, a block-scoped declaration, the 0x1900 base parked (parked-const) at five places or dropped, the operand order swapped, the casts dropped, the call moved among the slot clears. Best: `u32 r` at 23 differing lines, 664 vs 668 B (210): cc1 drops the `move a0,v0` copy and uses one register for both arms, the other lines are branch offsets. ps1-split has no site on the draw. Stays FUNCTIONAL; functest kept. |
