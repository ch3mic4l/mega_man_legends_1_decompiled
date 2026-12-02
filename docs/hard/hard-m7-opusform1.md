# Opus form pass 1 (m7-opusform1): nine stage near rows at 2-5 lines

BASE `4d92c74be8` (the Step 0 merge of master). Coder: Claude Opus 5.5, 2026-12-02, about 11:40 to 14:30. Seeds: permsweep3
(lane7 report, read-only) promoted none of the nine rows; its searches of F179, F246, F148 and F237 started from the committed
FUNCTIONAL bodies (best scores 50, 136, 235 and 4030), so each row here starts from the better of its newest hard-log form and
the committed body. "Lines off" is the `tools/diff.py FUNC --nonmatching --by-name` count of the differing instructions
(the `j` and `jal` target lines that only move with a neighbour's size in the scratch object are not counted; "linked" means
the normal build). Measured forms with diffs: `hard-m7-opusform1-variants.md`. No row was promoted: one (F237) matches but
cannot carry a FAKEMATCH marker, one (F246) has two lines no C form can close (a maspsx gap), the others stop on register
allocation or scheduling. The FUNCTIONAL bodies are unchanged. No live claim of another task covered a row.

| Row | Function | Lines off before -> best | Minutes | What was tried | Result, and why it stops |
|---|---|---|---|---|---|
| F237 | `st1d/text:St1d_step_damage_dispatch` | 2 -> 0 (linked MATCH, not committed) | 40 | fnlstage11's `byte-threshold-local` form, then 12 forms of the threshold test (operand order, mask, `u16`/`u32`/`s32` accumulator and threshold, threshold before the sum, the stored halfword read back, `+=`); permuter from that form (MJS `261202-115849-c0ac68`, score 0 at iteration 7,014). | **Stopped on the rule, not on codegen (question OF1-Q1).** `sound_id = 0xA0` in the else arm (beside `sound_pos`) instead of before the test closes the last two lines. The threshold local is not needed; `pos` copies as a plain `((StgRec *)linked)->pos = rec->pos`; `(s8)rec->f73` replaces `PS1_GET_S8_SCALAR`. Left: the eight bytes at +0x54 (`rot_x`, `f56`, `rot_z`, `f5A`) copy with `lwl`/`lwr`/`swl`/`swr` only through an eight-byte object, and `StgRec` has none there, so the form keeps a local `CopyAreas` view cast (a hand cast: [P4]/[P5] keep it FUNCTIONAL). The anchor reads from `pad1E0` use `PS1_GET_BYTES_S16` (a registered ps1-split macro). |
| F179 | `st0b/text_80101270:Stg_update_multi_part_actor` | 4 -> 2 | 25 + permuter | nearpass1's held brightness (`u32 brightness = 0x4210` before the loop) closes the constant order at +0x3734; for the `f09` toggle at +0x3934 (target `lbu v1`, ours `lbu v0`): ternary both ways, `!=` test, `switch` with default, a `u8` mode local, `i` reused, `!f09`, braces, `s32` brightness (9 forms, all 2 lines or worse); permuter seeded with the brightness form (MJS `261202-115728-cba3c8`). | **Stopped.** PERMUTER_RESULT_179. Even at 0 the body holds byte-offset casts (`*(u16 *)((u8 *)actor + 0xA)`, the companion's `+0x14`/`+0x1C` arguments), so a promotion needs a typed rewrite first. |
| F246 | `shl_0d/text:Shl_append_beam_segments` | 4 -> 4 | 25 | fnlstage11's `separate-loop-endpoints` form; for the `ori` register at +0x5A0: swapped endpoint order, `s32`/`u32` start, declaration order, the start inline at each use, `segment * 8` and `<< 3`, `+ 1`, `u8`/`u32` offset (10 forms, all 4 lines). | **Stopped: two of the four lines are a maspsx gap.** The target has a `nop` between `lw v0,0x1C(s1)` and `mult a2,v1` (+0x5B4, and +0x70C in the tail) because `mult` follows `mflo a0` within two instructions. ASPSX puts the `nop` there whenever the instruction between is a load: in the whole game's split asm `mflo; load; nop; mult` occurs twice (both here) and `mflo; load; mult` never. maspsx 2.56 (`tools/maspsx`, `_handle_mflo_mfhi`) skips the nop when the middle instruction is a load ("allow for $at handling later") and the later load check sees no use of `v0`. No C form can add those bytes; the row waits for a maspsx fix (carried). No permuter: it cannot reach 0. |
| F148 | `st05/text_8011A194:Stg_landing_sequence_step` | 20 -> 19 (plain C; nearpass1's 4-line form uses a codegen-only inline helper, [M7]) | 25 | Case 4 and case 6 share the height tail with `pos.y` in `v0`: a height local set in case 4 before the `goto` and in case 6 before the test and again after the spawn (19 lines; the tail and branch now match the target); the same with `s16`, `int`, `u32` local and `* 65536`; separate tails; a `goto` into the reload; case 4's statements in eight orders (all 19 or 20). | **Stopped.** With the height local, the case 6 structure matches; the local gets `a0` instead of `v0` because sched1 hoists case 4's `lh` above its constant stores, which lengthens its life across them. Over 10 lines, so no permuter. |
| F210 | `st14/text_8010CB98:St14_step_walk_and_turn` | 4 -> 4 | 25 + permuter | Both interpolation sites: operand order, cast of the difference, products in locals, a counter local (`s16`, `s32`), `--` in the expression, `f8 = f8 - 1`, the total in a local (11 forms, best 4); `cc1 -da` greg dump: the second product is `mflo` into a pseudo that local-alloc ties to the sum (`v0`); the target's `t1` means that pseudo conflicted with `v0`-`t0` there. Permuter from the committed body (MJS `261202-120634-1b2e68`). | **Stopped.** The permuter reported score 0 at iteration 2 only by declaring a private `unsigned long long func_8002FEA4(u8 *, s32, s32, s32)` in its context (the shared prototype in `include/stgmove.h` returns `void`); the same body in the unit stays at 4 lines (`tools/diff.py St14_step_walk_and_turn --nonmatching --by-name`: 4 differing lines, score 20). A private return type is the device already refused for this row ([M11]; permsweep2 recorded both refused prototypes), so the hit is not usable. It suggests the gap comes from how the call's return registers are modelled, not from the interpolation expression. |
| F175, F187, F195 | `st0a/text_80108794`, `st0c/text_80105868`, `st10/text_8010558C`: `Stg_track_player_pitch` | 17 -> 17 (nearretry2's 5-line form was not recorded as a diff and was not reproduced) | 25 | `s32`, `u32`, `s16` angles; the pre-call pitch kept and masked after the call (`u16` and `s32`); masking at each use in one or both branches; block-scoped angle locals; branch 2's own pair (9 forms, all worse). | **Stopped.** In the target each angle exists twice: the masked temporary feeds the first test and the first arm's calls, the variable (a saved register, copied in the delay slot) the second test and its calls, in both branches. Block-scoped locals reproduce the copy in branch 2 but on the wrong value. Over 10 lines, so no permuter. |
| F149 | `st05/text_8011A194:St05_step_dash_to_point_face_player` | 4 -> 4 | 20 + permuter | The turn amount: plain `f56`, `(u16)`, `(s16)` read, two steps, `+ 0x1000 - bearing`, negated, the direction store after the computation (one or both arms) (9 forms; the target loads `f56` after the direction byte store, ours hoists it above). Permuter from the committed body (MJS `261202-121155-991ac2`). | **Stopped.** PERMUTER_RESULT_149. The body also holds byte-offset casts (`(u8 *)obj + 0x508` and others). |

## Questions for the user

- **OF1-Q1** (F237): the byte-identical form needs an eight-byte copy of `StgRec` +0x54..+0x5B (`rot_x`, `f56`, `rot_z`,
  `f5A`). Options: (a) struct work: give `StgRec` an eight-byte rotation member there (an `SVECTOR`-shaped `rot` whose `vy` is
  today's `f56`; a large rename across every unit that uses `f56`, its own task); (b) admit a registered ps1-split macro that
  copies four adjacent real halfwords as one unaligned eight-byte block (PS1 arm the block copy, PC arm four field stores),
  then F237 can go FAKEMATCH(ps1-split, edited body); (c) leave it FUNCTIONAL. Recommendation: (b), one macro beside
  `PS1_COPY_BYTES8_WORDS`, reusable for the same shape elsewhere.

## Carried

- **maspsx `mflo; load; mult` nop** (F246): `tools/maspsx` omits the hazard `nop` ASPSX emits when a load sits between
  `mflo` and `mult`/`div`. A fix belongs upstream (the submodule is pinned); after it, F246's two nop lines go away and the
  row is 2 register lines from done. Evidence: the split-asm census above (2 with the nop, 0 without).
- **F179 and F149** need typed rewrites of their byte-offset casts before any promotion, whatever the permuter finds.

## Notes for later passes

- **Scheduling ties follow the RTL order of a set in each arm.** F237's last two lines were a constant assigned before the
  `if` instead of in the arm that uses it; the permuter found it in three minutes from a seeded form after five hand passes
  tried the compared values instead. Seed the permuter with the best recorded form (`--seed`, a `base.c` from
  `tools/permute.py`'s `prepare` on the patched file) rather than the committed body.
- **Check maspsx before chasing a `nop`.** When the target has a `nop` the scheduler cannot explain, grep the split asm of the
  whole game for the same instruction pattern with and without it before trying forms.
