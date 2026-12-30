# The 79 remaining FUNCTIONAL functions

At `55566cc2d5445ff4f6acd8d3444becdce9833084` (lane7 after merge and claim, 16 December), 79 functions account for **67,808 expected bytes**. Seventeen already have zero differing lines. For them the next useful work is usually a proof of what an access means or what a caller guarantees. For the rest, start with a family whose *first* difference repeats. [Five proposed tasks](#five-proposed-tasks) follow the inventory.

**Queue the two model walks first for plain MATCHING.** Their 104-word targets share the entire masked register pattern and their current nine lines differ in the same way. For FAKEMATCH, the best lead was a previously reverted 520-byte point effect (F238): it is FAKEMATCH(narrow-latch) since m7-reapply238 (`7734df2fbd`) and has left the pool, and its st19 twin F218 followed it (m7-pointrow1, `a1ac083b93`). The [sibling comparisons](#what-a-sibling-can-actually-supply) explain why a 97% opcode similarity elsewhere is weaker evidence.

| What to investigate first | Classes (row counts) | Rows | Already zero |
|---|---|---:|---:|
| Ownership, widths and bounds | EXT 11, MAT 7, RECT 3, COPY 3, BOUNDS 1 | 25 | 11 |
| Call, state and reachability proofs | CALL 5, ABI 3, ARG 3, LIVE 3 | 14 | 3 |
| Previously refused operations | RED 5, SEQ 6 | 11 | 3 |
| Instruction selection, allocation and scheduling | SET 6, ADDR 8, REG 5, SCHED 3 | 22 | 0 |
| Left the pool since the census (F238, m7-reapply238; F218, m7-pointrow1; both were ROW) | FAKEMATCH 2 | 2 | 0 |
| Frame and block reconstruction or special machine state | FRAME 3, SP 2 | 5 | 0 |

## Current disposition of the 79 rows (m7-taildocs1, 2026-12-17)

Every row below appears exactly once. Read from the source at the lane6 BASE `e268ee3c5d` (mml1-1.0 `cda756a6bb` merged; the
guard and marker in front of each function), the round logs, and the perm-hard round 2 ledger as read at 07:1x
(`~/.cache/mml-tmp/permhard2/ledger.tsv`, the orchestrator's; seeds done / running / pending; no seed has scored 0). The rows
with a decision live in the [Final and exact-form tables](../hard.md) of `docs/hard.md`.

**Update (m7-tailreport1, 2026-12-17 17:1x, at mml1-1.0 `de3bee2fa3`):** F218 is FAKEMATCH (m7-pointrow1) and the perm-hard
round 2 sweep had ended for 89 of its 90 seeds with no hit (the live ledger read at 17:1x; [results per row](#perm-hard-round-2-results-m7-tailreport1)).
The per-function closing table, with totals measured by `tools/progress.py`, is [tail-final.md](tail-final.md).

**Close (m7-tailclose1, 2026-12-18, on mml1-1.0 `c82a240e08`):** the tail is finished. The sweep is complete (90 of 90 seeds
done, 0 hits; the last, F109 seed 6, scored 31423 in job `261217-175555-e82c3c`). The 29 rows with a refused exact form are
PS1-exact (m7-ps1exact6, m7-ps1exact7, m7-ps1exact8; no row stopped, F116 included), F227 is MATCHING (m7-halfpair227) and the
22 rows still FUNCTIONAL are all final. The table below is the end state; each inventory row further down keeps its lane's
text and, where the row is done, the commit on mml1-1.0 (the lane's own commit in brackets).

| Disposition | Count | Rows |
|---|---:|---|
| MATCHING (plain C) | 3 | F035, F036 (m7-walkmask1); F227 `Stg_step_scaled_motion` (st1a): [m7-halfpair227](hard-m7-halfpair227.md), the halfword-pair lead |
| FAKEMATCH | 3 | F216 `Stg_spawn_linked_records` (st17): FAKEMATCH(F1, parked-const, edited body) by m7-handround2 (lane7, tip t1188, merged); F238 `St1d_step_burst_then_fade` (st1d): FAKEMATCH(narrow-latch) by [m7-reapply238](hard-m7-reapply238.md) and reapply238b (`7734df2fbd`, tip t1197, merged; P-Q1 bounded selector, first matched by [nearretry3](hard-m7-nearretry3.md#near-row-retries-lane7-2026-12-01) and reverted then only for a branch clash [C4]); F218 `St19_step_point_fx_then_flag` (st19): FAKEMATCH(narrow-latch) by [m7-pointrow1](hard-m7-pointrow1.md) (`a1ac083b93`, merged as `de3bee2fa3`: a `u8` row copy over a typed `PointEffectWork` view; the 10 lines of the scratch compile were relocation spellings, the linked build is byte-identical) |
| PS1-exact, landed ([P21], `PS1EXACT(rule)` arm) | 49 | F019, F063, F065, F066, F088, F123, F132, F150, F155, F157, F161, F165, F174, F177, F182, F189, F192, F200, F203, F207, F210, F213, F220, F229, F230, F234, F236, F239, F243, F244, F245; F006, F025, F057, F060, F104, F114, F116, F117, F121 (m7-ps1exact6); F001, F087, F097, F098, F100, F131, F135, F146, F152 (m7-ps1exact7) |
| Hand-written assembly tier (TAILPLAN-Q2c) | 2 | F004, F005 |
| Approved PS1-exact candidates remaining under ZERODIFF-Q1 (b) | 0 | none: m7-ps1exact6, m7-ps1exact7 and m7-ps1exact8 landed all 29 |
| Final (FUNCTIONAL, finished) | 18 | F032 (m7-tailfinal2: the exact form needs the refused `absolute_externs` route, F032-Q1 (b); perm-hard 2 done, best 3792), F109 (m7-colourlife109: the colour-lifetime lever tried, 36 forms, no match; perm-hard 2 done, best 28477), F241 (m7-exitshape241: the group-0 exit shape tried, 18 forms, no match; perm-hard 2 done, best 300); F075, F118, F247 (m7-tailfinal1); F017, F018 (ringlife1); F020, F139 (handround2; perm-hard 2 done, best 130 / 329); F021 (handround3; perm-hard 2 done, best 110); F022, F023, F024 (cdcall1: only the refused `absolute_externs` route, F032-Q1 (b)); F194, F208, F232 (sparkabi1); F217 (hardhand8; perm-hard 2 done, best 3803) |
| Open: a lead named in its log and not tried, FUNCTIONAL (m7-tailreport1fix1) | 0 | none now: F227's lead ([hardhand5](hard-m7-hardhand5.md#left), the fixed position typed as halfword pairs) was tried by m7-halfpair227 and matched (the MATCHING row above) |
| Permuter sweep over with no hit (perm-hard round 2), FUNCTIONAL, final | 4 | F062, F094, F134, F215: all 6 seeds done. F062, F094 and F134 also had their hand round (handround1 / handround2). All four final. The sweep's other three rows (F032, F109, F241: all 6 seeds done, F109's seed 6 scored 31423) are in the Final row above since m7-tailfinal2: the levers their logs named were tried without a match (F109, F241) or cannot close the row (F032). Per row: [tail-final.md](tail-final.md) |
| **Total** | **79** | |

Totals at the close (m7-tailclose1; the rows of this table: 3 + 3 + 49 + 2 + 0 + 18 + 0 + 4 = 79): **57 of the 79 are
byte-identical on the PS1** (3 MATCHING, 3 FAKEMATCH, 49 PS1-exact, 2 in the hand-written assembly tier) and **22 stay
FUNCTIONAL, all final** (the 18 of the Final row and F062, F094, F134, F215 of the sweep row; 32,292 B; by name and reason in
[tail-final.md](tail-final.md)). No candidate and no open lead is left. The 49 PS1-exact rows are the 20 landed before the
closing report (m7-ps1exact2 to m7-ps1exact5) and the 29 of ZERODIFF-Q1 (b); with the five pilot functions, which were never
census rows, the tier holds 54 functions. The hand-written tier holds 11 (these 2 and the nine cd_loader block functions).
The sweep also ran F060 and F216 (6 seeds each, no hit): evidence only, not a reopening.

## How to read the inventory

* MJS `261216-181857-ba4cf1` ran `make check`, `make expected`, the `tools/progress.py` unit measurement with separate FAKEMATCH counting and, for **each** `functional` key, `.venv/bin/python tools/diff.py FUNCTION --unit UNIT --nonmatching --full --width 160`. B is the expected symbol size. Lines is the tool's current summary (5,629 in all), including operand, address and jump-table differences. Zero means scratch MATCH. Neither zero nor equal length certifies a legal C body or replaces a normal linked comparison. Trial figures in the notes below belong to the linked logs, sometimes to older bodies or by-name probes.
* Measured groups are main 35 / 35,048 B, stage 40 / 28,012 B, shell 2 / 1,348 B, LOGO 1 / 480 B and support 1 / 2,920 B. The dispatch snapshot's 44 main and 33 overlay give the same total but differ from these unit keys. [Nine hand-written functions](../lane-rules-promotion.md#matching-rulings-matching-means-plain-c-the-user-rules-any-new-case-docscompilermd-section-7) and [five PS1EXACT](../lane-rules-promotion.md#fakematch-and-pads) are already outside this pool. A source guard alone overcounts.
* IDs cross-reference [fnlcensus1](hard-m7-fnlcensus1.md#full-inventory-coverage). Unit and function together identify the current comparison, even for repeated names and the [relocated F109](hard-m7-fnlcensus1.md#full-inventory-coverage). Each row has one primary obstacle. A demonstrated refusal takes precedence over tempting small residuals. Otherwise the class names the earliest useful mechanism suggested by the diff and trial history, with uncertain causes called out. Links select the most useful prior counterexample or trial, including work under older names. Rule references use the [promotion checklist](../lane-rules-promotion.md#the-loop) and [FAKEMATCH restrictions](../lane-rules-promotion.md#fakematch-and-pads).

## Architectural stack pointer (SP)

Both C stubs are eight bytes. The missing work changes the machine stack itself. The cheapest shared action is to preserve the split and compare the scope of any proposed tier change with [M29 and TAIL-Q2b](../lane-rules-promotion.md#matching-rulings-matching-means-plain-c-the-user-rules-any-new-case-docscompilermd-section-7). The high-stack pair belongs to the named nine in another unit. Neither a C frame experiment nor borrowing that pair's disposition is justified.

**Disposed (TAILPLAN-Q2c, user 2026-12-17; m7-hasmtier2):** both rows joined the hand-written assembly tier (`tools/handasm.py`, [FM8-R R4](../lane-rules-promotion.md)): INCLUDE_ASM on the PS1, the PC C and its functest kept, outside every pool; no attempt was made. See the [Final](../hard.md) table.

| ID | Unit | Function | B | Lines | Class | Decisive observation and previous evidence |
|---|---|---|---:|---:|---|---|
| F004 | `main/game_states` | `Stack_switch_scratchpad` | 32 | 6 | SP | [Save incoming SP and switch to scratchpad](hard-m7-fnlmain10.md#linked-census-and-merge-dispositions), six instructions missing. |
| F005 | `main/game_states` | `Stack_restore_scratchpad` | 24 | 4 | SP | [Restore from the saved-SP address](hard-m7-fnlmain10.md#linked-census-and-merge-dispositions), four missing. |

## Call contract (CALL)

Compare register lifetimes in *callers* under the true shared declaration. The [four earlier zeros](hard-m7-promo1hits1.md#m7-promo1hits1-r1-the-promo1-permuter-sweeps-five-score-0-hits) depend on converting a void call to a value-producing call. [M11]/[P5] exclude the private prototypes, and [the return-use survey](hard-m7-calleetype1.md#m7-calleetype1--callee-prototypes-in-near-matches) defeats a blanket header change. Only the three product consumers below have the same residual pattern. The arity case needs a separate callee proof and has a negative result already.

| ID | Unit | Function | B | Lines | Class | Decisive observation and previous evidence |
|---|---|---|---:|---:|---|---|
| F087 | `main/collide_moji_hud` | `Moji_cmd_call_selected` | 112 | 11 | CALL | Cursor store and load scheduling, +8 B. [None of 591 direct calls](hard-m7-calleetype1.md#m7-calleetype1--callee-prototypes-in-near-matches) consumes a result. **done: PS1EXACT(M11/P5 incompatible-call, bound-overrun)** (`834c7b6ad9` (lane commit `5bfdfb13aa`)). |
| F210 | `st14/boss_and_lake_group` | `St14_step_walk_and_turn` | 1076 | 4 | CALL | Two product/add pairs want t1 instead of v0. [Rounding residue at the exit](hard-m7-f210ret1.md#result) fails the return-value test. done: PS1EXACT(M11/P5) at `a38d5dc288` (lane commit `03767ef0da`) |
| F213 | `st17/orbit_actor` | `St17_cursor_effect_start` | 280 | 2 | CALL | One extra outgoing store, another source changed. [Five arguments give zero but the sixth is read](hard-m7-fablepass13.md#f213-st17_cursor_effect_start), outside [M43]. done: PS1EXACT(M7/P5) at `aec2188abf` (lane commit `98026dfd0c`) |
| F229 | `st1a/boss_and_shots` | `Stg_colour_fade_step` | 436 | 8 | CALL | Four product/add pairs want t2 instead of v0. [Bitmap residue](hard-m7-calleetype1.md#m7-calleetype1--callee-prototypes-in-near-matches) is unused. done: PS1EXACT(M11/P5) at `e6b8ac5d33` (lane commit `03b8234955`) |
| F230 | `st1a/boss_and_shots` | `Stg_colour_fade_step_alt` | 436 | 8 | CALL | Same four pairs. [Zero changed the fog setter's return and added a temporary](hard-m7-promo1hits1.md#m7-promo1hits1-r1-the-promo1-permuter-sweeps-five-score-0-hits). done: PS1EXACT(M11/P5) at `e6b8ac5d33` (lane commit `03b8234955`) |

## Refused redundant work (RED)

Use existing compiler dumps as a cheap filter. Only try a form if a real, already required data dependence could reproduce the invariant order, frame or load. [LOOP-Q1(c)](hard-m7-loopthresh1.md#result) closes repeated count arithmetic under [M16]. The [five-movable threshold](hard-m7-loopthresh1.md#why-loopcs-movable-threshold-measured) explains why another cursor spelling alone is a poor bet. Similarly, an outgoing-argument explanation for two address saves fails on the [three-argument call](hard-m7-fablepass1.md#fable-pass-1-m7-fablepass1-batch-110-of-the-functional-rows-21-100-lines-off). Keep the evidence for those exclusions.

| ID | Unit | Function | B | Lines | Class | Decisive observation and previous evidence |
|---|---|---|---:|---:|---|---|
| F088 | `main/collide_moji_hud` | `Moji_cmd_CE_name_entry` | 1316 | 17 | RED | All 17 are immediates here. The [linked zero relied on a dummy position read](hard-m7-fableswarm1.md#m7-fableswarm1-one-off-fable-promotion-swarm-19-functional-rows-15-promoted), refused under [P13]. |
| F097 | `main/start_menu` | `Start_strip_digits_draw` | 240 | 60 | RED | +12 B. [S14 by-name zero](hard-m7-loopthresh1.md#why-loopcs-movable-threshold-measured) repeats the invariant and uses a word tag. **done: PS1EXACT(M16)** (`1f30ff9087` (lane commit `4f1426c062`)). |
| F098 | `main/start_menu` | `Start_pair_digits_draw` | 236 | 53 | RED | +12 B. [P14](hard-m7-loopthresh1.md#why-loopcs-movable-threshold-measured) needs the same forbidden count recomputation. **done: PS1EXACT(M16)** (`1f30ff9087` (lane commit `4f1426c062`)). |
| F182 | `st0b/effects_and_shots` | `Stg_aim_state_start` | 372 | 22 | RED | 0x20 versus 0x28 frame. [Two saves of one position address](hard-m7-fnlstage7.md#stage-functional-pass-7) fail [M37 R2]. done: PS1EXACT(M37 R2) at `72a271cc76` (lane commit `d00835993c`) |
| F189 | `st0d/boat_shop_scenes` | `Stg_aim_state_start` | 372 | 22 | RED | [Identical deficit and duplicate saves](hard-m7-fnlstage7.md#stage-functional-pass-7). A sibling frame cannot justify both live stores. done: PS1EXACT(M37 R2) at `72a271cc76` (lane commit `d00835993c`) |

## Global ownership and extent (EXT)

Build one map of actual defining objects, addresses, field types and extents from other users. Start with the two cursor overruns and the three alias cases. Only a real layout could support a named access. [FM8-R R1](../lane-rules-promotion.md#fakematch-and-pads) explicitly refuses the alias trio. [FP7-Q1](../lane-rules-promotion.md#fakematch-and-pads) requires two real symbols and an independently attested, correctly typed view. Shrinking an array, crossing into a neighbour or binding another declaration to the same address fails this test. F006 already refutes a mechanical member conversion.

| ID | Unit | Function | B | Lines | Class | Decisive observation and previous evidence |
|---|---|---|---:|---:|---|---|
| F001 | `logo/main_80011A64` | `Logo_fade_setup` | 480 | 11 | EXT | +16 B. [Two word stores](hard-m7-fnlstage11.md#stage-functional-pass-11) lack ownership of the upper bytes across separate globals [M27/M34]. **done: PS1EXACT(M27 wide-store)** (`ab74ea4597` (lane commit `b04f2914cd`)). |
| F006 | `main/game_states` | `Screen_curtain_draw` | 324 | 74 | EXT | A scalar buffer base and cast gap view recover the reloads. [The declared member costs 36 lines](hard-m7-fablepass13.md#f006-screen_curtain_draw) and a larger frame. **Done** in `d57d68301d` (lane commit `c001893748`) (m7-ps1exact6, ZERODIFF-Q1 (b)). The PS1 arm uses a scalar display-buffer alias and an indexed Game_work gap under `PS1EXACT(P5 / F006-Q1)`. |
| F019 | `main/cd_loader` | `Sound_stop_used_slots` | 168 | 20 | EXT | [Sequence cursor reaches +0x24 in a 32-byte table](hard-m7-promo4.md#stay-functional-item-1-files-no-branch-changes) in the old exact form [P5]. |
| F025 | `main/cd_loader` | `Cd_supervise` | 336 | 36 | EXT | +4 B. [Scalar declaration loses real array extent](hard-m7-fnlmain4.md#findings-in-inventory-order) [M6]. [Allocation and retained address](hard-m7-promo5.md#read-no-new-idea-kept-as-their-newest-rows) blocked a plain match. **Done** in `4e2a94b0e5` (lane commit `417ed20eea`) (m7-ps1exact6, ZERODIFF-Q1 (b)). The PS1 arm uses separate result-buffer aliases for the two calls under `PS1EXACT(FM8-R R1 / M6)`. |
| F057 | `main/camera` | `Camera_build_orbit_matrix` | 880 | 40 | EXT | [Three-halfword objects viewed as full vectors](hard-m7-fnlmain8.md#main-functional-pass-8-m7-fnlmain8-second-attempt-after-fnlmain7) via refused aliases. **Done** in `c6f43ec1ba` (lane commit `84f3194e8c`) (m7-ps1exact6, ZERODIFF-Q1 (b)). The PS1 arm uses an aliased x store before the scratchpad y store under `PS1EXACT(FM8-R R1)`. |
| F065 | `main/stage_fx` | `Stage_effect_pickup_test` | 296 | 0 | EXT | [Read crosses from Pickup_reach into the next object](hard-m7-fnlmain8.md#main-functional-pass-8-m7-fnlmain8-second-attempt-after-fnlmain7) [P5]. |
| F100 | `main/memcard_save` | `Score_records_init` | 396 | 79 | EXT | [Flat word indices across Rec16 elements](hard-m7-fnlcensus1.md#recorded-refused-exact-forms) fail [M34]. [Typed assignment](hard-m7-fablepass3.md#fable-pass-3-m7-fablepass3-batch-310-of-the-functional-rows-21-100-lines-off) still costs 34. **done: PS1EXACT(M34)** (`50eb1425fd` (lane commit `e73032e546`)). |
| F114 | `main/pool_bearing` | `Pool_flush_pending_frees` | 328 | 42 | EXT | [Scalar aliases for array storage](hard-m7-fnlmain8.md#main-functional-pass-8-m7-fnlmain8-second-attempt-after-fnlmain7), even at equal size. **Done** in `90200ce59f` (lane commit `0c98ba6664`) (m7-ps1exact6, ZERODIFF-Q1 (b)). The PS1 arm uses scalar aliases of the two bank heads under `PS1EXACT(FM8-R R1/M6)`. |
| F121 | `main/fog_chase` | `Actor_test_pool_room` | 244 | 38 | EXT | [Typed pool plus four word views of byte counters](hard-m7-fnlmain8.md#main-functional-pass-8-m7-fnlmain8-second-attempt-after-fnlmain7) require the same refused alias device. **Done** in `c905b40eed` (lane commit `085cd0c2c7`) (m7-ps1exact6, ZERODIFF-Q1 (b)). The PS1 arm uses a typed pool alias and four word clears under `PS1EXACT(FM8-R R1)`. |
| F155 | `st05/timed_trial` | `St05_step_message_35` | 432 | 0 | EXT | [Mid-record extern or indexing outside 15 records](hard-m7-fnlstage6.md#stage-functional-pass-6-st00-through-st07) [M6/P5]. |
| F174 | `st09/tile_triggers_and_shootables` | `Stg_spawn_pass_class21` | 924 | 179 | EXT | −44 B and a different frame. [Earlier turn-table zero](hard-m7-ovlpromo5.md#dispositions) permits negative kind indices relative to a two-object array [M6/P5]. done: PS1EXACT(M6/P5) at `b742601b84` (lane commit `6c258da9c9`) |

## Matrix and dispatcher views (MAT)

Use one offset diagram per record kind, showing *complete* input and output widths, live translation fields, the real dispatch signature and any escaping address. Rule out partial MATRIX views before form work. [FP7FIX-Q1](../lane-rules-promotion.md#fakematch-and-pads) covers the registered eight-word call. [F066-Q1](../lane-rules-promotion.md#fakematch-and-pads) covers two copies and a reset. Neither admits the remaining hand casts. For the initializer trio, [removing the frame pad alone](hard-m7-stgpromo5.md#dispositions) cost 14 lines and removing the narrow copy cost six. Even a frame witness would leave the overlapping object.

| ID | Unit | Function | B | Lines | Class | Decisive observation and previous evidence |
|---|---|---|---:|---:|---|---|
| F063 | `main/stage_fx` | `Stage_fade_step` | 1296 | 0 | MAT | [ObjFn takes a byte pointer](../lane-rules-promotion.md#fakematch-and-pads). A typed handler breaks the call and a hand conversion fails D17 despite the [matrix work](hard-m7-fablepass7.md#fable-pass-7-m7-fablepass7-the-seven-functional-rows-101-128-lines-off-that-fablepass6-left). |
| F066 | `main/effect_scale_radial` | `Effect_scale_start` | 848 | 0 | MAT | [Other byte-offset casts survive both macros](hard-m7-f066fm1.md#m7-f066fm1-main-effect_scale_start-towards-fakematch-f066-q1-a) [P4/D17]. |
| F132 | `st00/ruin_objects` | `Stg_breakable_tip_over` | 432 | 0 | MAT | [Rotation-only view overlaps live translation storage](hard-m7-fnlstage6.md#stage-functional-pass-6-st00-through-st07) [P5]. |
| F192 | `st0e/switches_and_objects` | `Stg_init_entry_object` | 1084 | 0 | MAT | [Rotation-only MATRIX plus narrow copy and frame dependency](hard-m7-fnlstage11.md#stage-functional-pass-11) [P5/M31]. |
| F200 | `st13/objects_and_actors` | `Stg_init_entry_object` | 1084 | 0 | MAT | [Same overlap and frame](hard-m7-fnlstage11.md#stage-functional-pass-11). Preserve the callee-visible pointer. |
| F203 | `st13/objects_and_actors` | `Stg_actor_variant_step` | 2324 | 0 | MAT | [Matrices inside padding at +0x228 and +0x268](hard-m7-st13view1.md#why-the-matrices-still-block-promotion). A local copy changes the passed address and casting the pad still fails [P5/D17]. |
| F207 | `st14/stage_objects` | `Stg_init_entry_object` | 1084 | 0 | MAT | [Third rotation-only view](hard-m7-fnlstage11.md#stage-functional-pass-11). Translation and typed gap trials leave the narrow-copy problem. |

## Stage rectangle addressing (RECT)

Use a single comparison of the declared rectangle columns, their real packed widths and operand order in each overlay. [Named columns left five commutations](hard-m7-fnlstage11.md#stage-functional-pass-11). A hardware address macro for game storage fails [M27], and a cast word read still fails [P5]. Stop on st07 independently if area seven can select the following object. Copying the two zeros cannot fix that index.

| ID | Unit | Function | B | Lines | Class | Decisive observation and previous evidence |
|---|---|---|---:|---:|---|---|
| F123 | `st00/stage_entry_and_intro_cues` | `Stg_entry_setup` | 524 | 0 | RECT | [Absolute STAGE_RECT accesses](hard-m7-heldmatch1.md#held-body-results) remain refused even with a permitted scratchpad carry. |
| F161 | `st07/attract_demo` | `Stg_entry_setup` | 348 | 9 | RECT | [Area seven reads element seven of seven](hard-m7-framesib2.md#m7-framesib2-r1-lane6-frame-sibling-and-carry-temp-rows-allowed-devices-edited-bodies) in the backdrop path [P5]. done: PS1EXACT(P5 bound-overrun/M5 F354/M27/M15) body at `f08ca59fd1` (lane commit `8256109004`) |
| F236 | `st1d/stage_entry_and_path_actor` | `Stg_entry_setup` | 360 | 0 | RECT | [Absolute rectangle base and hand word load](hard-m7-fnlstage11.md#stage-functional-pass-11) [M27/P5]. |

## Refused access or store sequence (SEQ)

For each suspect local, identify its first real consumer and any intervening call or store through another base. Use that evidence to screen the sequence against [M26/M33/M37](../lane-rules-promotion.md#matching-rulings-matching-means-plain-c-the-user-rules-any-new-case-docscompilermd-section-7). The transient writes and early read below have failed this test. For F104, even [all 32 GTE wait subsets](hard-m7-gtewait1.md#m7-gtewait1-r1-the-gte-one-statement-lever-on-five-functional-mesh--model-draw-functions-fsw1-w6) gave the same by-name result. Treat F152's combination as unapproved, including where one ingredient has a class of its own.

| ID | Unit | Function | B | Lines | Class | Decisive observation and previous evidence |
|---|---|---|---:|---:|---|---|
| F104 | `main/model_tables` | `Effect_draw_queued_sprites` | 1172 | 75 | SEQ | [Three residue operations on unset locals](hard-m7-fablepass5.md#questions-for-the-user) in the reverted hit. FP5-Q5(c) closed it. **Done** in `d091ab334a` (lane commit `dd09cbca56`), layout tag in `6bbd5bf709` (lane commit `a51079b52d`) (m7-ps1exact6, ZERODIFF-Q1 (b)). The PS1 arm uses three PS1_RESIDUE components on the line path under `PS1EXACT(FP5-Q5 / P5 unset-local)`. |
| F131 | `st00/ruin_objects` | `Stg_scaling_object_init` | 224 | 4 | SEQ | [Advancing the f08 read across independent stores](hard-m7-nearretry1.md#near-row-retries-m7-nearretry1-r1) fails [M26]. Named retention ruling. **done: PS1EXACT(M26)** (`98acbbe291` (lane commit `52907e5759`)). |
| F150 | `st05/stage_objects` | `Stg_spawn_player_orbit_shot` | 368 | 0 | SEQ | [Transient unscaled vertex stores and readback](hard-m7-fnlstage6.md#stage-functional-pass-6-st00-through-st07) [D10/M1]. Typed alternative 24. |
| F152 | `st05/stage_objects` | `Stg_hit_spin_step` | 980 | 8 | SEQ | −16 B. [Zero updates](hard-m7-fableswarm2.md#f152-st05-stg_hit_spin_step-980-b-worker-w5-stays-functional) need cancelling arithmetic or a comma and parked zero [D2/P5]. Parked zero alone leaves two signed loads wrong. **done: PS1EXACT(M1 D2)** (`1db6aaab0f` (lane commit `91578c5a27`)). |
| F157 | `st06/path_movers_and_talkers` | `Stg_path_mover_step` | 1232 | 0 | SEQ | [Write-only frame local](hard-m7-fnlstage6.md#stage-functional-pass-6-st00-through-st07) [D6] and unchecked goal index. Compatible inputs cost 73. |
| F239 | `st1d/gunner_and_patrol` | `Stg_init_object_with_children` | 404 | 0 | SEQ | [Raw displacement controls operand order](hard-m7-fnlstage11.md#stage-functional-pass-11) [D7/RB3]. [Permuter zero](hard-m7-stperm3.md#inventory-and-eligibility) did not repair it. |

## Transfer width and partial overlap (COPY)

Compare the copy sites against siblings at the level of bytes read *before* any potentially aliasing write. Check the real object, callee type and signed index domain first. A donor can show instruction order without proving alias safety. [The scoped overlap helper](../lane-rules-promotion.md#fakematch-and-pads) is for at most eight bytes. Two independent eight-byte moves can destroy the second half of a 16-byte source. F146 already [defeated the direct aggregate hit](hard-m7-stperm1.md#dispositions).

| ID | Unit | Function | B | Lines | Class | Decisive observation and previous evidence |
|---|---|---|---:|---:|---|---|
| F146 | `st05/leashed_route_actors` | `Stg_init_support_choice_actor` | 324 | 27 | COPY | [Fixture witnesses partial overlap](hard-m7-fnlstage6.md#stage-functional-pass-6-st00-through-st07) [P5]. [Four scalar loads first](hard-m7-nearretry2.md#near-row-retries-batch-2) still give 16 at 336 B. **done: PS1EXACT(P5 overlap)** (`eaaf7974ca` (lane commit `fe2a0d56a7`)). |
| F165 | `st09/ground_attacker` | `St09_init_ground_offset_actor` | 356 | 6 | COPY | [Word aliases recover ordering](hard-m7-fnlstage7.md#stage-functional-pass-7) around the hit clears. [Signed slot extents](hard-m7-stgpromo5.md#dispositions) and owning fields unproved [P5/M34]. done: PS1EXACT(P5/M34) at `76ddc9f1e1` (lane commit `56fe6f5be9`) |
| F177 | `st0a/woods_boss` | `Stg_woods_boss_step_circle` | 1092 | 4 | COPY | [Coordinates carried into call argument](hard-m7-fnlstage7.md#stage-functional-pass-7). A private fourth-word layout lacks a shared contract [P5]. [F1 costs 20](hard-m7-stgpromo5.md#dispositions). done: PS1EXACT(P5/M15) at `f43d113ad1` (lane commit `0e6c037c57`) |

## Masked row and full-width point index (ROW)

Split the selector lifetime from the slot it retrieves. Two independent ten-byte row calculations and a bounded register copy have a real [countdown sibling](../../src/ovl/st1d/gunner_and_patrol.c#L610). The mask bounds the row alone. [Native point indexing was refuted](hard-m7-fnlstage11.md#stage-functional-pass-11) on st1d. Preserve the whole slot domain through translated addresses and check the st19 writer at its original width.

| ID | Unit | Function | B | Lines | Class | Decisive observation and previous evidence |
|---|---|---|---:|---:|---|---|
| F218 | `st19/near_actors_and_gun_foes` | `St19_step_point_fx_then_flag` | 440 | 31 | FAKEMATCH | Was ROW: −28 B, loses a saved register; [the cached countdown zero](hard-m7-fnlstage11.md#ruling-proposals-and-private-matches) hid the high byte of the +0x360 halfword write. **Done ([m7-pointrow1](hard-m7-pointrow1.md), `a1ac083b93`): FAKEMATCH(narrow-latch)**, a `u8` row copy and a typed work view that keeps the halfword owner. |
| F238 | `st1d/stage_entry_and_path_actor` | `St1d_step_burst_then_fade` | 520 | 40 | FAKEMATCH | Restored the [bounded selector](hard-m7-reapply238.md) in 7734df2fbd. The declaration records the cost of widening `row_index`. |

## Reachability and lifetime (LIVE)

Trace all writers to the point of consumption. An observed in-range sample is inadequate. For the two shell reads, [price rows and ordinary menu paths](hard-m7-fnlbound2.md#enhancement-purchase) leave competing writes to bit 17 and [retained cursors on earlier paths](hard-m7-fnlbound2.md#answer-list-swaps) open. No escape was demonstrated. Prove or disprove those two shared edges before any more C. For the slot-free case, establish allocation and survival across transitions.

| ID | Unit | Function | B | Lines | Class | Decisive observation and previous evidence |
|---|---|---|---:|---:|---|---|
| F220 | `st1a/title_sequence` | `Stg_transition_step` | 532 | 0 | LIVE | [Deferred free requires a live slot zero](hard-m7-fnlstage11.md#stage-functional-pass-11) [P5/RB3]. Synthetic non-null examples cannot prove the invariant. |
| F244 | `shl_05/landing_shot` | `Shl05_initialize_shot` | 616 | 0 | LIVE | [Signed +0x51E indexes eight rows](hard-m7-fnlbound2.md#player-weapon-byte-bound-audit-m7-fnlbound2-r1) [P5]. [Plain named-field and pointer trials](hard-m7-fabletest1.md#forms-measured) lost the repeated loads. |
| F245 | `shl_09/attached_effect` | `Shl09_update_attachment_matrix` | 732 | 0 | LIVE | [Signed +0x53C has the same 0..7 obligation](hard-m7-fnlbound2.md#player-weapon-byte-bound-audit-m7-fnlbound2-r1). [Registered scalar read](hard-m7-fabletest1.md#forms-measured) only addresses code generation. |

## By-value spark endpoints (ARG)

All three are +40 B with 38 register and 21 stack differences each. Compare the **caller and callee together** using the actual [two-word endpoint](../../include/ovl/stgsparkline.h#L6). The callee wants a word member. The caller wants eight halfword reloads where [nine initialized constructions produced four words](hard-m7-astrapass10.md#fix-round-2). A change of argument alignment is only useful if both sides keep their real ABI. [P10](../lane-rules-promotion.md#ps1-exact) covers a by-address block copy. [Pad omission by value, explicit pad stores and member-only residue](hard-m7-ovlpromo2.md#fix-round-m7-ovlpromo2fix-r1) all failed the two-copy review or diff. Do not assume a third-copy exception.

| ID | Unit | Function | B | Lines | Class | Decisive observation and previous evidence |
|---|---|---|---:|---:|---|---|
| F194 | `st0e/switches_and_objects` | `Stg_fx_sparks_update` | 864 | 103 | ARG | [Explicit pads cost seven lines](hard-m7-ovlpromo2.md#fix-round-m7-ovlpromo2fix-r1) even on the older close form. By-value residue fails D17. |
| F208 | `st14/stage_objects` | `Stg_fx_sparks_update` | 864 | 103 | ARG | [Same review reversal](hard-m7-ovlpromo2.md#fix-round-m7-ovlpromo2fix-r1). Packed seed still 53 at 856 B. |
| F232 | `st1a/effects` | `Stg_fx_sparks_update` | 864 | 103 | ARG | [Same 53-line floor in the three-way trial](hard-m7-astrapass10.md#fix-round-2). Preserve initialized arguments. |

## Constant placement and allocation priority (SET)

Read the compiler's loop notes, weighted reference count and live interval at the first competing definitions, as [demonstrated on the three counters](hard-m7-f060fm1.md#the-cause-global-allocation-priority-of-the-three-loop-counters). Test on one walker first. A useful form has to move a definition or a *real* use without extending an unrelated live range. [Eleven scope and order changes](hard-m7-fbmain1.md#the-forms-measured-both-copies-every-value-the-same-verdict-for-f035-and-f036) and [four searches](hard-m7-fbmain1.md#permuter-step-3) did not solve the pair. The unmeasured parked constant is a [P3 device](../lane-rules-promotion.md#fakematch-and-pads) at best. Do not count it as a plain solution.

| ID | Unit | Function | B | Lines | Class | Decisive observation and previous evidence |
|---|---|---|---:|---:|---|---|
| F035 | `main/world_draw` | `Map_walk_models_mode01` | 416 | 9 | SET | Mask materializes before 0x7fffffff. [FBM 12 fixes the order but swaps mask and end in s5/s6](hard-m7-fbmain1.md#the-forms-measured-both-copies-every-value-the-same-verdict-for-f035-and-f036). **Done (m7-walkmask1, `0b651412da`): MATCHING in plain C, the mask set after the first word's clear and the group end after the word's clear ([log](hard-m7-walkmask1.md)).** |
| F036 | `main/world_draw` | `Map_walk_models_mode23` | 416 | 9 | SET | Same four register, three immediate and two displaced lines. [Same installed FBM 2](hard-m7-fbmain1.md#result). **Done (m7-walkmask1, `0b651412da`): MATCHING in plain C, the mask set after the first word's clear and the group end after the word's clear ([log](hard-m7-walkmask1.md)).** |
| F020 | `main/cd_loader` | `Sound_init` | 436 | 40 | SET | [Three linked lines left at size](hard-m7-hardhand7.md#disposition). Loads 127 before clearing two arguments and forming the queue address. F1 alone failed. One hand round (m7-handround2, 29 new forms, `hard-m7-handround2.md` on lane7): no match, stays FUNCTIONAL; final. |
| F060 | `main/camera` | `Stage_idx_apply_choices` | 1068 | 57 | SET | +20 B. Counter priorities rotate. [Six trial zeros](hard-m7-f060fm1.md#byte-identical-forms-not-committed) depend on extra weighting and a halfword stride device [P5]. [Doubled F1](hard-m7-f060fm1.md#questions-for-the-user-through-the-orchestrator) is out. [One hand round](hard-m7-handround3.md) (2026-12-17): legal best 56 lines by name at the exact size; a single wrapper is no loop level to flow; the exact form is the refused doubled one: now approved for PS1-exact. **Done** in `dbc09262f5` (lane commit `b550ea87a8`) (m7-ps1exact6, ZERODIFF-Q1 (b)). The PS1 arm uses a paired request read, a six-halfword stride and nested loop wrappers under `PS1EXACT(M1 F060-Q1 / P5)`. |
| F134 | `st02/opening_flight_scene` | `Stg_scene_phase_step` | 360 | 10 | SET | The two display steps must survive the angle update. [Two large screens](hard-m7-hardhand6.md#stg_scene_phase_step) prefer a 17-line subtraction form by score. Uninitialized pointer seed fails [P5]. [One hand round](hard-m7-handround1.md) (2026-12-17): 16 forms moving the accum load, best ties at 10 lines / 650; sched places the load freely, no match. |
| F215 | `st17/point_actors_shots` | `St17_draw_sphere_quads` | 496 | 62 | SET | −24 B. [Color folds zero, then radius and spill placement drift](hard-m7-opusswarm2.md#f215-st17-st17_draw_sphere_quads-496-b-worker-w4). [Moving the combine either side of allocation](hard-m7-sphquads2.md#f215-st17_draw_sphere_quads-b7-st17) failed to beat 25. |

## Address formation and rematerialization (ADDR)

Map each address to its real owner and trace its last use through the next call. Compare the CD paths with already matching neighbours before trying to split a base into shorter lived references. A changed small-data cell is a diagnostic only. [The broad cell sweep](hard-m7-tailtool1.md#functional-compiler-survey) and the G0/G32 counterexamples below give no authority to set per-symbol flags [D1]. Where a scalar would solve it, first check whether that scalar is actually an object. New declarations for interior addresses have already failed that test.

| ID | Unit | Function | B | Lines | Class | Decisive observation and previous evidence |
|---|---|---|---:|---:|---|---|
| F022 | `main/cd_loader` | `Cd_read_buffer_start` | 228 | 32 | ADDR | +4 B. [D_80098814 and Cd_result](hard-m7-fnlmain10.md#linked-census-and-merge-dispositions) compete across calls. Expected address recomputation changes save use. |
| F023 | `main/cd_loader` | `Cd_state_read_range` | 688 | 53 | ADDR | −8 B. [Output buffer for successive calls](hard-m7-fnlmain10.md#linked-census-and-merge-dispositions) stays live instead of being reloaded. |
| F024 | `main/cd_loader` | `Cd_state_read_chunks` | 3236 | 233 | ADDR | −4 B. [Two bank bases in s5/s3](hard-m7-fnlmain10.md#linked-census-and-merge-dispositions). Count includes 26 jump-table lines downstream. |
| F032 | `main/world_draw` | `Backdrop_draw_layers` | 1320 | 164 | ADDR | [Address materialization changes the saved set](hard-m7-bdlayers1.md#result), 125 register lines. Da32u failed. [Three absolute externs refused](hard-m7-fableswarm2.md#f032-main-backdrop_draw_layers-1320-b-worker-w2-stays-functional) (F032-Q1). **Final** (m7-tailfinal2, 2026-12-17): the [measured byte-exact form](hard-m7-fableswarm2.md#f032-main-backdrop_draw_layers-1320-b-worker-w2-stays-functional) needs the route the user refused twice (F032-Q1 (b); TAILPLAN-Q1's NOT list) and its body was [not kept](hard-m7-bdlayers1.md#where-it-stands); the sweep came back far (best 3792), so no hand attempt; reopens only on a user ruling that admits new absolute externs. |
| F062 | `main/stage_fx` | `StgFx_step_effect` | 592 | 7 | ADDR | [First D_800B5338 base and one halving register](hard-m7-stgfxshape1.md#result). Ea/32u worse. [Second alias refused](hard-m7-opusswarm2.md#f062-main-stgfx_step_effect-592-b-worker-w5). [One hand round](hard-m7-handround1.md) (2026-12-17): the by-symbol update needs a scalar declaration of the word (expand, `memory_address()`): a PS1-exact question; no new form. |
| F094 | `main/collide_moji_hud` | `Hud_draw_weapon_gauge` | 520 | 38 | ADDR | −4 B. [Weapon_slot_stat_tables folded into the low half](hard-m7-fbmain2.md#f094-hud_draw_weapon_gauge-520-b-frame-0x38), 0x7fff late. Actual loop hoists too much. Volatile lacks evidence. One hand round (m7-handround2, 18 new forms, `hard-m7-handround2.md` on lane7): no match, stays FUNCTIONAL; perm-hard 2: all 6 seeds done, best 412, no hit ([results](#perm-hard-round-2-results-m7-tailreport1)): final. |
| F139 | `st03/area_spawns_and_forest_scenes` | `St03_step_area_2_scene_select` | 724 | 37 | ADDR | +4 B. [Scene_work.f24 keeps s2 saved](hard-m7-fbxarg1.md#finding-l2-does-not-reproduce-asm-fact-2). Scoped extra argument and symbol view still miss. One-line scalar extern route fails [P5]. One hand round (m7-handround2, 22 new forms, `hard-m7-handround2.md` on lane7): no match, stays FUNCTIONAL; final. |
| F234 | `st1a/effects` | `Stg_place_owner_orbit_sprite` | 536 | 59 | ADDR | −36 B. [SceneIdView spans two separate scene bytes](hard-m7-opusform8.md#the-exact-form-not-committed-it-needs-the-view-m34-refuses) [M34]. Legal paired-byte helper still 25. [One hand round](hard-m7-handround3.md) (2026-12-17): eight legal spellings (forms 2, 3, 5 to 10), best 16 lines at the exact size (form 2, score 655); two refused controls apart from them (forms 1 and 4, a `u16` member or index read over the two scene bytes, OF8-Q1 (c) class: 12 lines, score 60, names only). Only those give the in-struct MEM (expand): a PS1-exact question. done: PS1EXACT(M34 scene view) at `ec1767c06b` (lane commit `a23d553755`) |

## Incoming register state (ABI)

Follow each callee's first use back through *every* reaching definition at the caller. A read of the incoming register requires a real value or proof that all paths overwrite it. A zero PC substitute has a counterexample below. [MC-Q2 and PROMO-F138-Q1](../lane-rules-promotion.md#fakematch-and-pads) cover named calls only. A private two-argument prototype for a three-argument consumer remains refused [M11/P5].

| ID | Unit | Function | B | Lines | Class | Decisive observation and previous evidence |
|---|---|---|---:|---:|---|---|
| F116 | `main/nearobj_collide` | `Nearobj_collide_pairs` | 416 | 51 | ABI | [F118 takes two arguments on PS1](hard-m7-opusswarm2.md#f116-main-nearobj_collide_pairs-416-b-worker-w2) and retains its own stack slots. The PC still passes `keep`. **Done** in `908b847afa` (lane commit `d0407d1372`), ID mask expressed by byte position in `96b781cc92` (lane commit `85342269f4`) (m7-ps1exact6, ZERODIFF-Q1 (b)). The PS1 arm uses `PS1_DRAW_TIMER_LAST()`, flag halfwords, a masked link XOR and a count alias for the clear under `PS1EXACT(M11 / M10 / P5 / FM8-R R1)`. The [absolute count extern](hard-m7-fp6sa1.md#further-rows-that-hold-the-address-by-number) proved unnecessary. |
| F118 | `main/nearobj_collide` | `Nearobj_pair_collide` | 2060 | 363 | ABI | +300 B. [Endpoint persists from the prior call](hard-m7-opusswarm2.md#f118-main-nearobj_pair_collide-2060-b-worker-w2). Two-call result distinguishes 52 from 37. A zeroed residue breaks PC behavior. |
| F135 | `st02/opening_flight_scene` | `Stg_scene_step_start` | 792 | 42 | ABI | +12 B, seven jump-table lines. [Residue still three, Cd_enqueue_2 zero leaves the third argument stale](hard-m7-fableswarm2.md#f135-st02-stg_scene_step_start-792-b-worker-w6-stays-functional). F135-Q1(b) keeps it out. **done: PS1EXACT(M7/P5 incompatible-call)** (`c77f2e80d1` (lane commit `b71df38ef3`)). |


## Saved registers and live ranges (REG)

Compare where a matching sibling first defines and last needs each cursor, scalar or reload. Trace the first reversed pair back to the compiler's cost and interference data. Stop once a proposed split changes the load count, the owner or a required signed conversion. Declaration shuffles, overlapping aliases and changes to the third argument's type have direct negative evidence below.

| ID | Unit | Function | B | Lines | Class | Decisive observation and previous evidence |
|---|---|---|---:|---:|---|---|
| F017 | `main/cd_loader` | `Load_screen_spin_step` | 796 | 151 | REG | +16 B. [Phase in a2, current 0x38 frame against 0x40](hard-m7-fnlmain10.md#linked-census-and-merge-dispositions). Check the values spanning calls before padding. |
| F018 | `main/cd_loader` | `Load_screen_close_ring` | 1624 | 113 | REG | At size, 38 register and 65 immediate lines. [Buffer byte and db swapped, mask displaced, counter address held instead of re-formed](hard-m7-clsring1.md#step-2-hand-forms-for-the-project-compiler). Plain Fade_ctl alias failed PC bounds. |
| F021 | `main/cd_loader` | `Sound_mixer_step` | 1024 | 52 | REG | +4 B. [Saved word and access vs sequence cursors](hard-m7-hardhand2.md#sound_mixer_step). Eleven-line alternative uses an overlapping column [M1]. [One hand round](hard-m7-handround3.md) (2026-12-17): 14 slot-loop forms, legal best 23 lines at the exact size; loop.c reduces one address giv (mode) where the target combines two led by the sequence byte; no match. |
| F117 | `main/nearobj_collide` | `Nearobj_pick_screen_centre` | 1444 | 56 | REG | [Four early s1/s0 definitions ahead of s6/s7/s3](hard-m7-nearobjshape1.md#result). Object-only 40, full link 56. The exact form retains padding and D7. [One hand round](hard-m7-handround3.md) (2026-12-17): four one-pass wrappers around the set-up, ties at 40 or worse; only an eliminated counter moves the two sets behind the hoists; no match. **Done** in `fc301b7cee` (lane commit `3af4e7b740`) (m7-ps1exact6, ZERODIFF-Q1 (b)). The PS1 arm uses a typed player alias, a flags pointer and frame padding under `PS1EXACT(FM8-R R1 / D7)`. |
| F217 | `st19/near_actors_and_gun_foes` | `St19_step_aim_release_child` | 912 | 140 | REG | −24 B, 105 register lines. [F1 fixes parent s2 alone](hard-m7-hardhand8.md#why-the-retry-stops). Work pointer s3 and signed yaw call still wrong in the 50-line trial. |

## Scheduling and delay slots (SCHED)

Compare the last pre-reorganization instruction stream with the scheduled one. Only try moving a real computation when its source exists before the slot, its destination is free on both edges and the instruction is legal in that slot. Distinguish an absent definition (F216), a definition the pass fails to move (F241), and hardware transfer latency (F109). One generic branch rewrite has little promise.

| ID | Unit | Function | B | Lines | Class | Decisive observation and previous evidence |
|---|---|---|---:|---:|---|---|
| F216 | `st17/air_battle_timeline` | `Stg_spawn_linked_records` | 1096 | 25 | SCHED | −4 B. [Eight-line candidate](hard-m7-hardhand4.md#st17-stg_spawn_linked_records-srcovlst17air_battle_timelinec-1096-b) still shares header 1 with the animation clamp, loses the separate delay-slot load and reloads X late. Duplicate arms rejoin. **Done (m7-handround2, lane7, merging as tip t1188): FAKEMATCH(F1, parked-const, edited body)**, 1096 / 1096 B; see `hard-m7-handround2.md` (lane7 / mml1-1.0 once merged). |
| F241 | `st1d/key_door` | `Stg_spawn_pass_nodes` | 1248 | 5 | SCHED | +4 B. [Group-one initialization misses the head compare slot](hard-m7-hardhand4.md#st1d-stg_spawn_pass_nodes-srcovlst1dkey_doorc-1248-b) even with the REG_DEAD issue removed. [Column change](hard-m7-spawnpass1.md#result) regresses. [One hand round](hard-m7-handround1.md) (2026-12-17): `i = 1` before the head compare and row-pointer forms, 31 to 103 lines, none better; reorg cannot steal the set (s3 live on the fall-through). [Exit shape](hard-m7-exitshape241.md) (m7-exitshape241, 2026-12-17): 18 forms of group 0's / group 1's exit, none byte-identical; only peeling group 0's loop (+200 B) fills the slot. **Final: lever tried, stays FUNCTIONAL.** |
| F109 | `main/actor_math` | `Model_block_draw` | 984 | 214 | SCHED | +8 B. [GTE transfer waits and depth slots](hard-m7-modelblkshape1.md#colour-transfer-slots-and-searches). 896 combinations still 185 at 992 B. A size hit alone leaves the AVSZ waits unresolved. [Colour lifetime](hard-m7-colourlife109.md) (m7-colourlife109, 2026-12-17): the colour is sampled once per list (PC body fixed, now 215 lines at 992 B, score 12652); 36 forms, none byte-identical. **Final: lever tried, stays FUNCTIONAL.** |

## Frame and block structure (FRAME)

First account for real address-taken locals, saved registers, outgoing arguments and unused slots from the compiler dumps. Stop if closing the frame requires a dead local or merely uncovers a different block graph. F075 needs its opening type dispatch understood before another whole-function screen. F247 needs a legal record layout as well.

| ID | Unit | Function | B | Lines | Class | Decisive observation and previous evidence |
|---|---|---|---:|---:|---|---|
| F227 | `st1a/boss_and_shots` | `Stg_step_scaled_motion` | 704 | 47 | FRAME | Equal size, 0x30 vs 0x40 frame. [Even with the frame closed](hard-m7-hardhand5.md#st1a-stg_step_scaled_motion-f227-structural-stopped-early) the draw pointer, X/Z reads and two pos.y stores differ. **MATCHING since m7-halfpair227** ([log](hard-m7-halfpair227.md)): halfword-pair reads of the fixed position, pos.y stored twice, per-arm s16 clamp bound (the frame). |
| F247 | `support/support_screen` | `Support_draw_weapon_list` | 2920 | 580 | FRAME | −52 B. [0x98 vs 0x40 frame, 415 plain vs 229 refused](hard-m7-opusswarm2.md#f247-support-support_draw_weapon_list-2920-b-worker-w8). Current comparison has 131 s0/t5 substitutions. [M34] still applies. |
| F075 | `main/collide_moji_hud` | `Map_part_collide` | 9532 | 1707 | FRAME | −468 B. [Type mask, saves, diagonal copies and cross-jump](hard-m7-partcoll1.md#still-open-unchanged-from-fableswarm1). [654 depends on dead work](hard-m7-partcoll1.md#permuter-m7-partcoll1fix1) and still misses size. |

## Read before the array (BOUNDS)

For descending cursors, establish the last *read* on the termination edge before sharing a loop shape. Here the index is known, so proving the row count cannot help. [Early exits and guarded reads](hard-m7-scrollshape1.md#step-2-hand-forms-project-compiler) have already been tried. The safe form stays unless an actual enclosing object is established or a separate tier is authorized.

| ID | Unit | Function | B | Lines | Class | Decisive observation and previous evidence |
|---|---|---|---:|---:|---|---|
| F243 | `st1e/sprite_scroll_textures` | `Stg_scroll_sprite_list` | 512 | 24 | BOUNDS | At size, 20 register lines. [Exact trial reads row −1 after row 0](hard-m7-scrollshape1.md#step-2-hand-forms-project-compiler) [P5]. [Pilot limit](hard-m7-scrollshape1.md#question) still applies. |

## Perm-hard round 2 results (m7-tailreport1)

TAILPLAN-Q1's permuter sweep (`tools/permute_sweep.py`, 15 functions x 6 seeds = 90 rows, each search an MJS job of at most 1,800 s),
read from the orchestrator's live ledger `~/.cache/mml-tmp/permhard2/ledger.tsv` on 2026-12-17 at 17:1x (89 rows done, 1 running) and completed since: **90 of 90 rows done,
0 hits** (the last row, F109 seed 6, is in the note under the table). A score is the permuter's own (0 = a hit; `none` = nothing better than the start form); it is not a count of differing
lines and is not comparable between functions. Attempts counts launches over the six seeds (a relaunch follows a lost or timed-out
job). The job is each seed's last search job, seeds 1 to 6 in order.

| ID | Unit | Function | Score per seed (1 to 6) | Best | Seeds | Attempts | MJS search jobs |
|---|---|---|---|---:|---|---:|---|
| F020 | `main/cd_loader` | `Sound_init` | 130 / 130 / 130 / 130 / 130 / 130 | 130 | 6 of 6 seeds done | 6 | `261216-221512-3bc9f0`, `261216-221224-25a30e`, `261216-221117-00e1e2`, `261216-221337-46de3b`, `261216-231311-0c70a2`, `261216-233205-241300` |
| F021 | `main/cd_loader` | `Sound_mixer_step` | 110 / 110 / 110 / 110 / 110 / 110 | 110 | 6 of 6 seeds done | 6 | `261217-040259-c6d871`, `261217-040956-b05c5b`, `261217-040911-e973b9`, `261217-043950-7c542b`, `261217-045058-88d848`, `261217-045657-516a68` |
| F032 | `main/world_draw` | `Backdrop_draw_layers` | 4213 / 3816 / 4213 / 3869 / 3792 / 4213 | 3792 | 6 of 6 seeds done | 12 | `261217-135209-c75f2c`, `261217-140004-550cc5`, `261217-135959-96dbd6`, `261217-140012-bc2a04`, `261217-143335-0d5640`, `261217-144211-238bab` |
| F060 | `main/camera` | `Stage_idx_apply_choices` | 745 / 713 / 745 / 713 / 713 / 511 | 511 | 6 of 6 seeds done | 10 | `261216-233325-085799`, `261216-232058-4fcbf0`, `261217-121027-106dcf`, `261217-121119-0964c0`, `261217-120945-a58d75`, `261217-121118-ea033f` |
| F062 | `main/stage_fx` | `StgFx_step_effect` | none / none / none / none / none / none | none better than the start | 6 of 6 seeds done | 12 | `261217-144046-f6c304`, `261217-144017-c7b613`, `261217-151415-caf43f`, `261217-151832-e609b9`, `261217-151851-abae9d`, `261217-152548-30b152` |
| F094 | `main/collide_moji_hud` | `Hud_draw_weapon_gauge` | 717 / 412 / 713 / 713 / 713 / 713 | 412 | 6 of 6 seeds done | 9 | `261217-154642-8c69d0`, `261217-155455-922c02`, `261217-155502-4f38ed`, `261217-014100-b76236`, `261217-014237-913e58`, `261217-014118-8e94e9` |
| F109 | `main/actor_math` | `Model_block_draw` | 29569 / 28477 / 29569 / 31472 / 28477 / 31423 | 28477 | 6 of 6 seeds done | 9 | `261217-082850-2ec746`, `261217-084924-bc6d89`, `261217-084748-7e6cc8`, `261217-084648-e92dfd`, `261217-160236-5cbd08`, `261217-175555-e82c3c` |
| F117 | `main/nearobj_collide` | `Nearobj_pick_screen_centre` | 11427 / 11404 / 11278 / 11278 / 11278 / 11278 | 11278 | 6 of 6 seeds done | 6 | `261217-045957-2ac992`, `261217-051017-736a98`, `261217-052817-a8be76`, `261217-052617-e6bc65`, `261217-053059-ed1ab5`, `261217-054530-2f5eee` |
| F134 | `st02/opening_flight_scene` | `Stg_scene_phase_step` | 300 / 370 / 370 / 370 / 370 / 300 | 300 | 6 of 6 seeds done | 8 | `261217-003955-69b010`, `261217-005001-97a8ab`, `261217-004815-206b18`, `261217-004935-30f577`, `261217-124308-1a9e5f`, `261217-124246-6d8880` |
| F139 | `st03/area_spawns_and_forest_scenes` | `St03_step_area_2_scene_select` | 450 / 450 / 450 / 450 / 329 / 350 | 329 | 6 of 6 seeds done | 6 | `261217-014529-ba50b1`, `261217-022438-0d5563`, `261217-022506-c1094a`, `261217-022726-c2507e`, `261217-025405-921140`, `261217-025832-e70109` |
| F215 | `st17/point_actors_shots` | `St17_draw_sphere_quads` | 2078 / 1923 / 1970 / 1713 / 1718 / 1888 | 1713 | 6 of 6 seeds done | 12 | `261217-124302-0b1038`, `261217-124348-6ab0de`, `261217-131444-9c1e05`, `261217-131951-75d3e6`, `261217-131806-ddb01a`, `261217-131914-093429` |
| F216 | `st17/air_battle_timeline` | `Stg_spawn_linked_records` | 422 / 266 / 276 / 226 / 401 / 266 | 226 | 6 of 6 seeds done | 6 | `261217-064637-3bfc8c`, `261217-070721-4a63e5`, `261217-070850-8c0235`, `261217-070711-76a9bd`, `261217-071935-2b36bc`, `261217-073955-111b37` |
| F217 | `st19/near_actors_and_gun_foes` | `St19_step_aim_release_child` | 3803 / 3803 / 3813 / 3803 / 3803 / 3803 | 3803 | 6 of 6 seeds done | 6 | `261217-055840-595a35`, `261217-060111-ce59c0`, `261217-061127-2bad88`, `261217-063039-11beb2`, `261217-063539-cc6601`, `261217-063608-8f1925` |
| F234 | `st1a/effects` | `Stg_place_owner_orbit_sprite` | 2668 / 2478 / 2641 / 2680 / 2688 / 2688 | 2478 | 6 of 6 seeds done | 6 | `261217-025506-5d7750`, `261217-025736-9cf955`, `261217-033619-a9e074`, `261217-033201-a88db1`, `261217-032940-7d1835`, `261217-034715-fd4ecb` |
| F241 | `st1d/key_door` | `Stg_spawn_pass_nodes` | 300 / 300 / 300 / 300 / 300 / 300 | 300 | 6 of 6 seeds done | 6 | `261217-074151-bf8d95`, `261217-073951-51eb1d`, `261217-075642-0e703e`, `261217-081349-c2c1ba`, `261217-081553-07558a`, `261217-081630-870a9b` |

F109 seed 6: its second job `261217-162306-3b0fb7` ended failed (exit 124, timeout) and the sweep asked again; read again at 18:0x
(m7-tailreport1fix1) the row was `running` on its third launch (preparation `261217-175059-595fff`, search `261217-175555-e82c3c`,
started 17:50). That search ended done with score 31423, so the sweep is complete: 90 of 90 rows done, 0 hits. The score did
not decide the row: the lever its log names was tried by m7-colourlife109 without a match, and F109 is final
([tail-final.md](tail-final.md)). F216 (FAKEMATCH since m7-handround2) and F060 (PS1-exact since m7-ps1exact6) were in the pool from before
their disposition; their scores are kept as evidence only.

## What a sibling can actually supply

[The successful burst trial](hard-m7-st0bburstshape1.md#st0b-radial-burst-0x80115068-520-bytes) borrowed the arc sibling's *one selected row across two trig calls*. An alternate compiler was useful for locating the problem. Do not rank by the old cell deltas alone. [tailtool1](hard-m7-tailtool1.md#functional-compiler-survey) counted masked words at equal offsets. In [12,160 cells over 98 functions](hard-m7-tailtool1.md#functional-compiler-survey) only Boot reached zero from an improvement. The shared CD gains were 56 to 55 and 804 to 798 on that metric. [The ring cell](hard-m7-clsring1.md#step-1-the-da0u-cell-is-not-a-better-shape) and [the effect cell](hard-m7-stgfxshape1.md#step-1-the-ea32u-cell-is-not-a-closer-shape-by-diffpy) both lost under direct diff. There is no compelling evidence here for a new compiler version, a file override or a primary jump-table problem. The isolated table counts on F024 and F135 follow earlier code differences.

MJS `261216-182829-7d63a9` on the same revision indexed the logs with `functriage` using the unit, current name and address alias, then compared the 79 targets against expected code from **10,025 measured functions**. To reproduce the search, take `dupes.gather_blobs("us")` and `families.symbol_extents`, retain extents of the measured size, decode each once, and make two multisets of overlapping six-instruction windows. Use opcode names (zero or invalid mapped to nop) for O, [word_shape](../../tools/psyq_detect.py#L814) for R (keeps registers, masks relocation fields). For each query score other MATCHING and FAKEMATCH functions by twice the multiset intersection divided by the total windows in both. Compare FUNCTIONAL peers separately. The table gives the rounded percentage and longest uninterrupted equal run in words in each representation (independent longest runs, no popular-token filtering). These are target-to-target comparisons. A copied expression still has to be legal for the new inputs.

| Target | Comparison | O % / run | R % / run | What transfers |
|---|---|---:|---:|---|
| F035 ↔ F036 | [Model walks](../../src/main/world_draw.c#L2238), both FUNCTIONAL | 100 / 104 | 100 / 104 | All of the register pattern. Validate both callback tables. |
| F194 ↔ F208 ↔ F232 | Three spark updates, all FUNCTIONAL | 100 / 216 | 100 / 216 | One trial can reject a caller shape cheaply. Each link and ABI still needs checking. |
| F229 ↔ F230 | Two colour steps, both FUNCTIONAL | 100 / 109 | 100 / 109 | Same product register at four sites. |
| F218 | [St19_emit_point_fx_until_flag_52](../../src/ovl/st19/near_actors_and_gun_foes.c#L2558), MATCHING | 57 / 58 | 56 / 58 | Strong local control. Widening its selector shares the multiply and loses 12 B. |
| F218 | [St1d_step_countdown_point_fx](../../src/ovl/st1d/gunner_and_patrol.c#L610), FAKEMATCH | 67 / 62 | 53 / 32 | Bounded row, second read, ten-byte stride. Check alignment separately. |
| F238 | Same countdown control | 62 / 64 | 15 / 12 | Same pattern, quite different allocated registers. |
| F018 | [Load_screen_expand_ring](../../src/main/cd_loader.c#L837), MATCHING | 46 / 33 | 25 / 23 | Separate heads for the quad loop and draw mode. |
| F017 | Same ring control | 20 / 33 | 14 / 26 | Shared packet linking, weaker evidence for setup. |
| F022 | [Cd_ring_read_start](../../src/main/cd_loader.c#L3148), MATCHING | 49 / 17 | 41 / 16 | Position pointer for conversion, symbol for later request. |
| F023 | [Cd_state_read_buffer](../../src/main/cd_loader.c#L2313), MATCHING | 28 / 19 | 21 / 17 | Address uses beside repeated calls. |
| F024 | Same buffer control | 13 / 40 | 11 / 22 | Local state path only. |
| F146 | [St03_init_slow_walk_actor](../../src/ovl/st03/talk_npcs.c#L656), MATCHING | 97 / 59 | 93 / 56 | **Reject direct transplant.** The near-identical prefix says nothing about overlapping arguments. |

Two attractive false leads deserve stopping rules. For F146 the st03 donor assigns 16 bytes directly. The [st05 site](../../src/ovl/st05/leashed_route_actors.c#L1852) needs a complete source snapshot before any stores, then the later position read in order. [By-value helpers, returned aggregates and snapshot variants](hard-m7-fnlstage6-variants.md#p028-stg_init_support_choice_actor) already lost. For F210 and F229/F230, restricting MATCHING controls to a product immediately added with the required destination register leaves seven t1 sites and one t2 site. Extending each pair both ways by opcode gives **three words** at best for F210 (`Stg_ring_rows_emit_fade`) and **two** for either colour step (`St1a_register_motion_segments`). That is evidence the register is attainable, with almost no evidence for a shared source form. The [callee evidence](hard-m7-calleetype1.md#m7-calleetype1--callee-prototypes-in-near-matches) still rules out changing the return type.


## Five proposed tasks

Ranked by likely **new plain MATCHING functions per active hour**. The estimates are planning judgments. The sample is small and heavily selected for past failures. Budget for a zero yield on any of these. The hours cover the proposed experiment, excluding queue and gate time. A probable device-only result is shown separately. If the immediate goal includes FAKEMATCH, do the point-row audit first.

| Rank | Experiment | Pool | Hours | Plain return worth planning for | Reason for order |
|---:|---|---|---:|---|---|
| 1 | Model walk allocation | F035, F036 | 2 | 0 or 2 | One pivot, full-length duplicate, right order already observed. |
| 2 | Point row and owner | none left (F238 done: FAKEMATCH, m7-reapply238; F218 done: FAKEMATCH, m7-pointrow1) | 2 | 0–1 | Long matching control for st19. Both rows were taken as FAKEMATCH(narrow-latch); no plain match came of it. |
| 3 | Packet pointer lifetimes | F018, F017 | 3 | 0–1 | Real same-file control, one candidate at size. Frame gap lowers the second chance. |
| 4 | CD call boundaries | F023, F022, F024 | 3 | 0–1 | Good small control, weaker transfer to the long dispatcher, some work already assigned. |
| 5 | Spark argument lowering | F194, F208, F232 | 4 | Plan for 0, upside 3 | Exact duplication, but both sides of the call must survive. Cheap early rejection. |

For all five, recheck live claims and the merged FUNCTIONAL list first. Drop solved rows. Read the linked failures before measuring. Use MJS and the project's fixed compiler and flags. Record the first changed instruction or allocation decision, both counts and sizes, and a source-only log for a miss. A promotion needs a valid body, the normal linked comparison, retained equivalence coverage and all applicable lane gates. Preserve existing passes. Count an allowed device only in its proper tier. The jobs below do not depend on any new ruling.

### 1. Order the mask and group end together

Claim `Map_walk_models_mode01` and `Map_walk_models_mode23`. On mode01 compare FBM 2 and FBM 12 under cc1 flow and global allocation dumps. Record the first schedulable point of the 31-bit clear and the live lengths, weighted uses and conflicts of the 24-bit mask and the 32-record end. If FBM 12 reverses their priority, combine its split first-word read with a group end **consumed by both the empty and nonempty paths**, once as the next group's start and once as the loop limit. Compare against defining the limit only inside the nonempty path. The [older shared limit](hard-m7-nearretry4.md#near-row-retries-d) alone left 15 lines, and the [search that reused the bitmap pointer](hard-m7-fbmain1.md#permuter-step-3) breaks iteration. Keep the bitmap independent, the real table and both mask uses. Reject unchanged priorities or damage to either path. Carry only a real change of order to mode23 and exercise empty, high-bit and last groups on both.

### 2. Recover two row calculations without narrowing the slot

After `st1dburstshape1` and any overlapping `st19shape1` work, compare `St19_step_point_fx_then_flag` with the [st19 sibling](../../src/ovl/st19/near_actors_and_gun_foes.c#L2558). Keep the actual halfword owner, extract only the low byte at each read, and test the sibling's signed timer lifetime with two independent masked row selections. Check the high byte survives and the later selector read observes any intervening write. **F238 is done** (FAKEMATCH(narrow-latch), [m7-reapply238](hard-m7-reapply238.md), `7734df2fbd`); the rest of this paragraph is the plan it followed, kept for the record. For `St1d_step_burst_then_fade` independently audit [the C4 revert](hard-m7-nearretry3.md#near-row-retries-lane7-2026-12-01), commit `40f723eac9`, against the current typed row, translated point access and flag-before-state order. Try the wide form first. A register-only 0..7 copy qualifies at most for [P-Q1](../lane-rules-promotion.md#fakematch-and-pads) with proof and retained extremes. Audit the enclosing work area and all copy widths too. Exercise selectors 0 and 7, slots 0, 10, 11 and 255, a failed allocation and the transition. Stop at an unsupported subrecord or a native out-of-bounds access.

### 3. Borrow the packet-linking lifetime from the expanding ring

Claim `Load_screen_close_ring` and `Load_screen_spin_step`. Align the two 33-word runs with [Load_screen_expand_ring](../../src/main/cd_loader.c#L837), starting at target/control word indices 337/123 and 161/182 respectively. Trace the buffer byte, loop ordering-table head, final head and tag masks from first definition through last consumer. Close-ring already reloads the head. Split the shared db and buffer locals by state and split the final head from the loop head as in the donor, keeping load sites and the PC-safe counter alias fixed. Check the resulting live ranges before changing spin-step's setup. On spin-step test only the shared packet-linking part and check mask placement against the four corner pointers. Stop if the trial duplicates a load, grows the frame or only replays [inlining the second db load](hard-m7-clsring1.md#step-2-hand-forms-for-the-project-compiler). Verify both buffers and final-frame transitions.

### 4. Separate the conversion pointer from later CD requests

Read the `cdshape1` outcomes first. Start with `Cd_state_read_range`, outside that pair. Build a call-by-call table of address expressions, pointee reads, intervening clobbers and actual saved registers against [Cd_state_read_buffer](../../src/main/cd_loader.c#L2313). For any still-open `Cd_read_buffer_start`, use [Cd_ring_read_start](../../src/main/cd_loader.c#L3148) as a second control. Its conversion consumes a local position pointer and its request names both globals again. Test this separation only where the alias or argument lifetime demonstrably differs from a prior trial. Apply a successful distinction to the corresponding state of `Cd_state_read_chunks`, keeping the two banks independent. Check every branch into that state and both ready/error paths. Stop if cc1 keeps the same address live. Skip any trial already covered by Pd/8u or the earlier [reload experiments](hard-m7-fnlmain10.md#linked-census-and-merge-dispositions). No new extern, volatile qualifier or flag override.

### 5. Test the spark ABI before constructing more endpoints

Claim the three `Stg_fx_sparks_update` copies in st0e, st14 and st1a. First use an isolated st0e trial with the real caller and callee. Compare the existing word-aligned endpoint with a halfword-aligned coordinate aggregate of the same size, passing **both ends fully initialized**. Inspect the argument alignment cc1 actually uses. [The reverted SVECTOR route](hard-m7-ovlpromo2.md#item-0-the-stg_fx_sparks_update-family) needed a split callee and unwritten pads. The specific test here is whether packing xy from the two unsigned halves at the slot store keeps its order in plain C and whether defining the whole source before projection allows all eight caller halfword loads without extra stores. End the experiment immediately if either side fails. [Splitting stores into the same word-aligned type](hard-m7-astrapass10.md#fix-round-2) already left four word reloads. [Omitting pad initialization](hard-m7-ovlpromo2.md#fix-round-m7-ovlpromo2fix-r1) is refused. Only if both sides survive, test the same compatible declaration across all callers and all three links with endpoint, brightness and extreme signed-coordinate coverage. Do not land a shared interface change that costs an existing match.

## Decisions outside the five

* **TAILCENSUS-Q1.** Should [P21](../lane-rules-promotion.md#fakematch-and-pads) remain a five-function pilot (A), or should a separate task evaluate just F243 and F019 as two-arm PS1EXACT candidates (B)? **Default A.** B would require fresh linked evidence, explicit labels for every refusal including the F019 loop device, unchanged safe PC arms, retained fixtures and separate counts. This would add zero plain matches. It would confer no permission on the rest of EXT or BOUNDS. **Answered (B)** (user 2026-12-16 21:35, m7-ps1exact4); the tier then left the pilot by ZERODIFF-Q1 (a) (2026-12-16), TAILPLAN-Q2b (2026-12-17) and ZERODIFF-Q1 (b) (a) (2026-12-17): [P21](../lane-rules-promotion.md).
* **TAILCENSUS-Q2.** Should the walker retry stay plain (A), or also measure [the previously excluded L2](hard-m7-fbmain1.md#the-forms-measured-both-copies-every-value-the-same-verdict-for-f035-and-f036) as a separate parked-const FAKEMATCH fallback for F035/F036 (B)? **Default A.** The general class exists under [P3]. The earlier brief explicitly left this use for a ruling. B would still require evidence for the local, the marker and clean checks for both copies. An unchanged allocation result on FBM 12 alone would not establish that L2 works.
* **[FBM12-Q1](hard-m7-fbmain1.md#permuter-step-3).** Should the split first-word read in F035/F036 remain diagnostic unless the logic requires it (A), or should these two walks get a specific exception on fresh linked evidence (B)? **Default A.** [No intervening store justifies the split](hard-m7-fbmain1.md#result) under [M1]. Test any allocation improvement again with the ordinary first-word clear.

Preserve the existing refusals on private prototypes, duplicated count work, unsupported scalar aliases, doubled F1 and overlapping copies. None of the five tasks needs those rules relaxed. Revisit only with new evidence about the object, the call or the exact observed access.
