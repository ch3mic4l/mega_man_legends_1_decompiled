# hard-m7-closerows3: one hand round on five close census rows (TAILPLAN-Q1)

Task m7-closerows3 r1 (lane6), user ruling TAILPLAN-Q1 (2026-12-16 22:01): one time-boxed attempt per function, the first differing
cc1 decision recorded, no refused construct applied. Rows: `Stg_aim_state_start` (st0b F182, st0d F189, one family),
`Stg_init_support_choice_actor` (st05 F146), `Actor_test_pool_room` (main F121), `Camera_build_orbit_matrix` (main F057).

Method: one scripted MJS job compiled each function's FUNCTIONAL body (control) and the attempt forms through the unit's own compiler
stages (`configure.cc_stages`, `m2ctx.unit_compiler`, gate D1: st0b/st0d/st05 `-G0`, main `-G32`, `-O2`, aspsx 2.56) with cc1 `-da`,
then compared each object with `tools/diff.py`'s `diff_function` against the expected object. Scratch only; no source body changed.

MJS jobs: `261217-003920-1ca702` (code snapshot for 5b81537d40, exit 0); `261217-010130-02fed4` (trial 1 at 0ef2d7b382: every row
stopped at "expected object missing" because the code-portable job had not run `ninja expected`; no figures); `261217-011952-3b0ae4`
(trial 2 at 0b973844e8, with `ninja expected`: the figures below, exit 0). A third job, `261217-013540-6a3bfb` (at d219a81807),
tried two more `Actor_test_pool_room` word-symbol forms (`wordsyms-offset-inc`, `wordsyms-slotptr-inc`); both stopped at COMPILE-FAIL
(the scratch file included `include/ps1ops.h` before the integer typedefs: parse errors at lines 289 and 415), so no figures. Both
still need the word alias symbols (fnlmain8 R1, refused), so they were not rerun.

| Row | Control (lines / score / size) | Form tried | Result | First differing decision | Outcome |
|---|---|---|---|---|---|
| st0b `Stg_aim_state_start` (F182) | 22 / 548 / 364 → 372 B | `rowargs-chain`: a two-word local array both holding the position address, `rowtab_args[1] = rowtab_args[0] = &rec->pos`, the call takes `[0]`; `rowargs-pair`: two separate stores | 11 / 358 / 372 B (both) | Control: the frame (local-alloc/reload: the target reserves two live stack words for the position argument, 0x28 against 0x20). With the array, the frame matches; what is left is sched1/sched2: `lbu v0,6(a0)` (the effect flags byte) is hoisted above `sb zero,3(a0)` / `sb zero,0xd(a0)` at 0x7e5c and above `li v1,1` at 0x7e90 (target keeps it after the spawn result stores, and takes `v1` for the constant 1). | Same family as fnlstage7 P076's `rowtab-two-position-words` (5/75), already refused ([M37 R2]: two live saves of one address); the second word is a dead store. Not applied; retain FUNCTIONAL. |
| st0d `Stg_aim_state_start` (F189) | 22 / 548 / 364 → 372 B | the same two forms | 11 / 358 / 372 B (both) | As st0b, at 0x4228 / 0x425c. | As st0b (fnlstage7 P087). Retain FUNCTIONAL. |
| st05 `Stg_init_support_choice_actor` (F146) | 27 / 1361 / 356 → 324 B | `direct-copies`: the snapshot local removed, `St05_support_choice_start_fix[0] = ((StgMove *)rec)->fix;`; `direct-copies-onecall`: plus one call with `f03 != 0 ? &f03 : NULL` | direct: 0 / 0 / 324 B (MATCH); onecall: 36 / 1585 / 296 B | Control: the frame (0x38 against 0x28: the StgPos32 snapshot is a stack temporary), then the destination address `lui a1,0x8013; addiu a1,0x7f58` is set up before the 0x15e store in the target and the four `lw` of the snapshot come later; the direct struct copy gives the target's block-move order. | The exact form is the known refused direct struct assignment: undefined for the fixture's partly overlapping placements ([P5]; fnlstage6 P028, ovlretry2, stperm1). A refused-construct form: logged for the PS1-exact question, not applied. Retain FUNCTIONAL. |
| main `Actor_test_pool_room` (F121) | 38 / 2515 / 240 → 244 B | `wordsyms-offset`: sized `u8 D_8009856C[16]`, three word externs `D_80098570/74/78` for the +4..+12 zeroing, `PS1_SET_BYTE_QUAD_WORD` for the first word, and the slot loop indexing `Pool_child_effect_records[off]` by a running offset | 42 / 2045 / 288 B | Control: the first instruction: the 16 count bytes are cleared by a byte loop (`sb zero` ×16 via `bgez`) where the target has four gp-relative `sw zero` word stores, and the slot base is held in `a1` where the target indexes the symbol (`lui at; addu at,at,a0`). With the form, the three word externs give the target's three gp stores, but `PS1_SET_BYTE_QUAD_WORD` on byte array elements expands to a call-like four-byte read sequence (0x1b50..0x1b78, +44 B), not one word store. | The only exact form is still the four word alias symbols (fnlmain8 R1, refused alias device). New three-word-extern form is worse; not applied. Retain FUNCTIONAL. |
| main `Camera_build_orbit_matrix` (F057) | 40 / 1050 / 880 → 880 B | `f1-store0`: the `D_800A39F0[0]` negation store wrapped in a one-pass block; `f1-copy`: the VECTOR block copy wrapped likewise | 60 / 4250 / 876 B; 54 / 2503 / 884 B | Control: global register allocation (greg): the product `mflo` goes to `t1` where the target uses `t0` (0xb5c, 0xb80, ...), because cc1 keeps the D_800A39F0 block-copy base live in `a3` for the following `[0]` store; the target stores `[0]` absolute. The wrappers move the store schedule but keep the base live. | The only exact form is still the symbol alias view (fnlmain8 R1, refused). Both wrappers worse; not applied. Retain FUNCTIONAL. |

Census lines (one per function): F182 / F189 stay RED (22: frame needs two live position saves, [M37 R2]); F146 stays COPY (27: exact
only by the refused direct overlap copy); F121 stays EXT (38: four word alias symbols needed); F057 stays EXT (40: alias view needed).
No census edit in this task (the census is not on this task's claim).

PS1-exact question candidate (not applied, [P21] is ruled for named rows only): st05 `Stg_init_support_choice_actor` matches byte for
byte with the direct struct assignment `St05_support_choice_start_fix[0] = ((StgMove *)rec)->fix;` (no snapshot local); the
FUNCTIONAL arm would keep the snapshot.
