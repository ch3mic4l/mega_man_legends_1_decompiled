# Fable form pass 10 (m7-fablepass10 r1)

BASE `fbf701165fa0dc0bc55d28f594ef564b8e9db117` (Step 0 merge of master). Claude Fable 5.2. Work started at 01:40 PST on 2026-12-05.
Eight FUNCTIONAL rows of the st00, st02 and st03 overlays: **F126, F127, F125, F136 and F137 FAKEMATCH; F134, F135 and F139 stay
FUNCTIONAL** (a closer F135 body was found and taken out again: see its row). Every measurement ran in MJS on off-branch scratch commits, as
`tools/diff.py FUNC --unit UNIT --nonmatching --by-name` measures (the unit's own compile with `-DNON_MATCHING` against the expected
object); each promoted form was also built with its wrapper removed, linked and compared, before its commit and again at it.

"Forms" counts measured bodies; some compile to the same code. The minutes are form work only (reading the target, writing forms,
reading listings), estimated from the submit times of the grids, not the time jobs ran.

| Row | Function | Lines off before → best | Form work (min) | Forms tried and lines off | Result and stopping point |
|---|---|---|---:|---|---|
| F126 | st00 `Stg_step_sprite_sequences` | 31 → 0 (opuspass4: 8) | 20 | 56 forms. Committed body 31 (316 B of 312 B); the counter through `*(volatile u16 *)&counter` with the count in an `s32` local 18 (304 B); the first cursor store in a one-statement block 7 (320 B); the id read, the counter clear and the two calls written in both arms of the `ticks <= 0` test 0. Controls: `counter++`, `++counter`, `counter += 1` and a plain `*(u16 *)&counter` all compile as the committed body; a `u16` or `s16` count keeps one extra register copy. | **FAKEMATCH(volatile, F1, D12, edited body)**. Stopped at the match. |
| F127 | st00 `Stg_step_sprite_sequences_alt` | 31 → 0 (opuspass4: 8) | 2 | 1 form: F126's with this copy's four globals, 0. | **FAKEMATCH(volatile, F1, D12, edited body)**. |
| F125 | st00 `Stg_step_sequences_ab` | 39 → 0 (opuspass4: 12) | 18 | 135 forms. Committed body 39 (356 B of 360 B); the counter through the volatile view with an `s32` count 12; the backward jump's add through a volatile view of the cursor 4; through `*(u32 *)&cursor`, a plain view of the volatile slot, 0. Controls: the add as `cursor = cursor + d * 4` 12, the offset in a local first 12 to 16. | **FAKEMATCH(volatile, edited body)**. Stopped at the match; formlint then showed `duration` matches as `s32` too, applied. |
| F136 | st02 `Stg_step_sequences_ab` | 39 → 0 (opuspass4: 12) | 3 | 1 form: F125's with this overlay's names, 0. | **FAKEMATCH(volatile, edited body)**, one commit with F125 (identical asm). |
| F137 | st02 `Stg_step_sequences_cd` | 39 → 0 (opuspass4: 12) | 3 | 1 form: F125's over the c/d cursors, 0 (its first scratch build failed: the entry type stood inside F136's wrapper at that revision; linked at the commit). | **FAKEMATCH(volatile, edited body)**. |
| F134 | st02 `Stg_scene_phase_step` | 10 → 10 | 40 | 156 forms and a permuter run (below). The committed body (first display word through a pointer local) 10; the same through a volatile view 10; the plain global 23. The phase word loaded ahead of the first display statement: 24 to 33 (the 0x15555 constant then comes first and the two display adds become subtractions of it, 352 B). The phase statement between the two display adds 24. The step in a local of its own, in each of those orders 10 to 33. The display word read, the phase word read, then the store (a local for the sum) 24. The phase as two statements (load, then add), in six placements 27 to 33. Permuter: 25 min on 8 cores from the committed body, score 525 to 300 at best (a candidate that reuses the phase local for the display word; not zero, not taken). | **Stays FUNCTIONAL**, body and comment unchanged (the comment edit with this pass's figures was reverted with F135's, same conflict). The original loads the phase word in the load delay of the first display word and adds to it ahead of that word's store; every form that puts the load there in the text changes the constant's register or the add's form. |
| F135 | st02 `Stg_scene_step_start` | 42 → 23 in scratch (804 → 800 B of 792 B); 42 in the tree | 22 | 17 forms. Committed body 42; the CD word set at the top of case 6 25; with `D_800C356C` stored ahead of the stage request 23; a player-record local in case 0 23 (796 B) or 42 without the late CD word; the CD word in an `else` 26. Diagnostics, refused: the two-argument call through an unprototyped view 5, with the player-record local 5, with `D_800C356C` first as well 0. | **Stays FUNCTIONAL**, body unchanged. The 23-line body was committed (`48932b7804`) and reverted under the skip rule [C4]: `tools/branchclash.py` reports `src/ovl/st02/opening_flight_scene.c` in conflict with branch `lane4` (its unmerged m7-namepass44 rename of the overlay words this case reads). The two edits to reapply after that merge: set the CD word to 0 at the top of case 6 in place of the initialiser, and store `D_800C356C` ahead of the stage request. The original passes two arguments and leaves a2 as it was; the C models that word and the brief refuses the two-argument call. |
| F139 | st03 `St03_step_area_2_scene_select` | 37 → 37 (728 B of 724 B) | 20 | 21 forms. Committed body 37; state 4's slot word and the spawned record in one local 52 to 55 (732 B); that with a sized array declaration, a cast or a struct view of the slot table 52 to 53; a volatile view 57. Diagnostics, refused: a scalar view of slot 0 under the committed body 31; with the shared local 1; with a zero passed to `Stg_run_queued_obj_handlers` through an unprototyped view as well 0. | **Stays FUNCTIONAL.** The original passes a zero to a function that takes no argument ([M16] refuses it); the scalar view alone would be a symbol-view device one line short. |

## Findings

- **A volatile view holds the address.** cc1 loads a global's address into a register once only when it cannot fold the address into each
  access. `*(volatile u16 *)&counter` does that for the three accesses of each counter (read, store, clear) and so reproduces the
  original's `a3`. No plain spelling of the increment does: `x++`, `++x`, `x += 1` and `*(u16 *)&x` give one object.
- **The opposite view frees the delay slot.** The cursors are declared volatile (their start functions need it). For the backward jump's
  `cursor += d * 4` the volatile read and store keep the shift ahead of the branch; through `*(u32 *)&cursor` the shift moves into the
  branch's delay slot as in the original.
- **The single 0x2A load.** F126's original loads the first call's constant once, ahead of the `ticks <= 0` branch. That is what two
  written copies of the tail give: the jump pass merges the common tail of the two arms and the delay-slot pass then lifts the first
  common instruction above the branch.
- **F139 and F135 are argument-bound.** Each reaches 0 lines only with a call whose argument list differs from the callee's declaration
  (one argument too many in F139, one too few in F135). Both are recorded as diagnostics and left out of the tree.

## Jobs

Base check `261205-014434-55ca87`. Grids: `261205-015428-529356` (118 forms), `261205-020039-c3552c` (46), `261205-020526-1253bf` (87),
`261205-021211-d71337` (ended 1 on the harness's own assert after the F125 forms; fixed), `261205-021552-91511b` (28, the first matches),
`261205-022020-536868` (14), `261205-023536-40496c` (7), `261205-023729-595401` (12), `261205-024005-8a22ce` (19),
`261205-024256-dd1028` (12), `261205-024309-3d482a` (5). Two earlier grids (`261205-015019-ae7e18`, and `261205-015241-6c4c18`, cancelled)
gave no usable figures: the harness then read the stale-ELF note as the verdict.
`261205-025527-3a4278` (24, F134). Permuter for F134: preparation `261205-025333-830d69`, search `261205-025430-a92d66`.
Commit checks: `261205-021917-dba98e`, `261205-023525-654cb6`, `261205-025306-a2c74d` (`make check` green; ended 1 on the job script's own
`-e` at a nonmatching comparison), `261205-025550-9695b4`, `261205-031050-a88322`.

## Two lints, one body

formlint showed after the promotions that `duration` (F125, F136, F137) and `next_ticks` (F126, F127) match as `s32` too and asks for
that plain form; both were applied in later commits (`0b18527b65`, `e4b23a6933`). `fakematch --check` then reports each of the five
as a FAKEMATCH body changed after its promotion. The two tools cannot both be clean without rewriting history; the tree keeps the
plain form and the five history findings are listed in the task's report for the reviewer's accepted-findings entries.

## Fix round

m7-fablepass10fix1 (`hard-m7-fablepass10fix1.md`): F125, F136 and F137 went back to FUNCTIONAL (the plain view of the volatile cursor is
undefined C; no form that keeps the volatile access matches); F126 and F127 were promoted afresh with their final bodies.
