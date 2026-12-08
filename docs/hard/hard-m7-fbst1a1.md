# m7-fbst1a1: st1a `Stg_draw_radial_bands` (F225)

Levers of the fburn prep note (2026-12-07). BASE `cc344edc32` (the mml1-1.0 merge), lane `swfix`. Every figure is from an MJS job:
a trial job applies its forms to the function in its own clone of the named revision, rebuilds and runs
`tools/diff.py Stg_draw_radial_bands --nonmatching --unit st1a/text_80117BCC` (plain, linked, for the `F-` and `x-` rows). No trial
code is on the branch. The target is 680 B (0x2A8).

## Result: MATCHING, plain C

`556a9c34fe` (promotion), `7f47b4a407` (lint comments, unsigned colour shifts), `f45b65be49` (naming pass). The body was rewritten
from the target; the earlier 50- and 77-line forms were not recoverable from their logs and were not needed.

What the match needed, against the levers:

| Point | Form that matches | Lever |
|---|---|---|
| Second age read `lbu` + shift pair (first read `lb`) | one `s16 age` local: `age = work->age[slot];` for the window test, then `age = work->age[slot] - D_80132DFC[band].start;`. cc1 narrows the subtraction to a halfword, so the byte is extended into a halfword register and the fold to `lb` does not happen; `start` is then read `lhu` with no cast. A separate `s16`/`s32` local for the elapsed value gives 78 to 84 lines. | L2: the cause is the halfword destination, not a register-held byte; (i) `u8 raw` and (iii) an `s8` local were not needed ((iii)-like rows `B-s8age-*`: 84 lines) |
| Spill slots 0x18 / 0x20 / 0x28 | `work` a typed pointer to the 0x440 block declared before `height`; `work->age[slot]`'s address is hoisted by the loop pass and gets the last slot. No `side` local. | L1: follows from the form, no declaration order was searched |
| `$a2` wide value + `$s5` copy, radius truncated at the product, height a spilled halfword | the same `s16 age`, `s16 radius`, `s16 height` locals: the copy and the late truncations are cc1's own for halfword locals. | L4 (no wide radius needed); the out-of-scope `size = delta` copy local of L3 was not needed |
| Angle in `$a0`, copied to `$s0` in `rsin`'s delay slot | `s16 angle`, the shade `if`/`else` between its assignment and the `rsin(angle)` call. `s32 angle`: 115 lines. Operand order and a `u16` field make no difference (same code). | L3-part: not needed, `StgRingBand.angle` stays `s16`; L6 not needed |
| Colour word | three `u8` locals set in an `if`/`else` (`red = (age + 1) * 8; green = red; blue = red;`), `packet[1] = 0x2E000000 \| ((u32)blue << 16) \| ((u32)green << 8) \| red;`. | L5's spelling `(blue << 16) \| ((green << 8) \| 0x2E000000) \| red` is 17 lines; the flat tag-first spelling is the one that matches |
| Packet stores | source order `[1] [2] [4] [3] [5] [7] [9] [6] [8]` ([M7]: independent stores); the scheduler emits `[4]` last. With `[4]` written last the function is 684 B. | (swpromo1's note: `packet[4]` after `packet[2]`) |
| Slot entry | `PS1_P(StgRingSlot, work->slots)[slot].pos.x` (written three times; the original reads the table address again after each call and store). | - |

No [P13]/[M1]/[M39] device: `age` holds a second value once the first is fully used ([M14], comment at the local); `work` is a typed
pointer with two fields used across calls ([M4]); `u8 band` and the `(u8)index` cast carry their asm evidence ([M3], formlint NEEDED
figures in the comments).

Open for the reviewer: `tools/subreclint.py --range` (not among the brief's checks) reports 5 findings on the two new file-local
views (MJS 261208-085800-541297): `StgRingTail.slots`, `StgRingTail.age` and `StgRingSlot.pos` have no second reading function
*under these type names* (M33), and `work->age[slot]` is `unproven` (non-constant index). The same storage is read elsewhere under
other views of this file: 0x4A0 as `StgRecSlots.f4A0` (`Stg_foe_take_kind_30_effect`), 0x4B2/0x4B3 as `StgTail440C.f72`/`f73`
(`Stg_foe_step_spinning_rings`, `Stg_foe_step_sequential_rings`, signed tests), and +0x14 is the record head's `pos`.

## Fix round m7-fbst1a1fix1 r1 (review P2 #1 and #2)

**Index contract (P2 #1, option (a)).** `index` is 0 or 1 and nothing else. The function has eight call sites, all in
`src/ovl/st1a/text_80117BCC.c`, each loading a constant into `$a1` in the linked code (MJS 261208-151705-b5b015 at the base and
261208-152733-a39000): `Stg_foe_step_spinning_rings` at 0x8011A6B8 (`move a1,zero`), 0x8011A6C4 (`li a1,1`), 0x8011A71C (0),
0x8011A744 (1); `Stg_foe_step_sequential_rings` at 0x8011B69C (0), 0x8011B74C (0), 0x8011B874 (`li a1,1` at 0x8011B868) and
0x8011B928 (1). The overlay holds no data word with the function's address (0 hits), so there is no indirect caller. The contract
is in the function comment. The functest ran slots 0..255 before (254 of them past `age[2]`); it now runs every seed with index
0 and with index 1 only (`pc-functest: PASS (418818 checks, 1 function(s))`). What the fixture gave up: the high bits of the
argument, which the asm masks off (`andi 0xFF`), are no longer driven, because no caller passes them. No PS1 code change.

**The five subreclint lines (P2 #2): accounted for, not fixed.** They cannot be cleared inside this function's scope: the lint
counts readers per type name, and the two views are file-local with one user; a non-constant index is `unproven` by rule.

| Line | Field, offset | The function's loads | Other readers of the same storage |
|---|---|---|---|
| `work->age[slot]` (two lines) | `StgRingTail.age`, 0x72 + slot (0x4B2, 0x4B3 of the record) | `lb` at 0x8011BE34 (window test), `lbu` at 0x8011BE70 with the shift pair (signed byte both times, `s8`) | index 0 or 1 by the contract above. `Stg_foe_step_spinning_rings` and `Stg_foe_step_sequential_rings` (`src/ovl/st1a/text_80117BCC.c`) count and test the two bytes signed as `StgTail440C.f72`/`f73`; `Stg_foe_init_combat_actor` clears them |
| `StgRingTail.slots` | 0x60 (0x4A0), `u32` | `lw` at 0x8011BF54, 0x8011BF94, 0x8011BFB8 | `Stg_foe_take_kind_30_effect` (`StgRecSlots.f4A0`, same stride 0x10C) and `Stg_foe_init_combat_actor` (stores it as `f60`), both `src/ovl/st1a/text_80117BCC.c`; `St1a_bob_one_cycle_then_set_flag_58` reads it to free the record |
| `StgRingTail.age` | 0x72, `s8[2]` | as the first row (the lint prints `lh/lhu`; the object code has `lb`/`lbu`) | as the first row |
| `StgRingSlot.pos` | 0x14 of a 0x10C-byte entry, `StgPos` (three `s16`) | `lhu` at 0x8011BF60 (x), 0x8011BFA0 (z, +0x18), 0x8011BFC4 (y, +0x16) | the entry at 0x4A0 is the kind-0x34 class-0x60 part record `Stg_foe_init_combat_actor` takes third; its handler `St1a_pool_60_handlers[0x34]` = `Stg_child_actor_run` runs `Stg_step_owner_driven_part`, which reads this position as `StgRec.pos` (copies to `pos2` and to +0xAC), and its phase `Stg_step_part_drop_and_rise` reads it too (`effect->f38 = part->pos`): two distinct readers, both `src/ovl/st1a/text_8011C870.c` |

Index 1 reads the 0x10C bytes after that record, the next slot of the same pool; which record sits there is not shown here.

## Trials

| Job (revision) | Forms | Result |
|---|---|---|
| 261208-081350-c9b6fb (`cc344edc32`) | 23: the base form `A0` (one `s16 age`, typed views, L5 colour, `[4]` last); angle `s16`/`s32`, `u16` field, product first; `(u16)` cast on `start`; `age` set then `-=`; separate `s16 delta` with `s16`/`s32`/`s8` age and a re-read; window test straight from memory; `u8 slot`; flat colour; `for (band = 0; ...)`; `slot` declared first; three statement orders | `A0` 26 lines, 684 B, score 1875 (the tree: 112). Same as `A0`: `u16` field, product first, `(u16)` cast, `u8 slot`, `for` init. Worse: `s32 angle` 115; `-=` forms 34; separate delta 78 to 84; memory test 84; `slot` first 39; orders 35 and 85. Flat colour 21. (The trial slot struct was 0x10E bytes here: two lines of each figure.) |
| 261208-082628-39178f (`cc344edc32`) | 18: slot struct 0x10C; 8 colour spellings x (`[4]` after `[2]`, `[4]` last); two controls | `[4]` after `[2]` gives 680 B. Tag-first flat and `(blue << 16) \| 0x2E000000 \| (green << 8) \| red`: 3 lines, score 180. L5 spelling: 17 lines, score 1120. Flat blue-first: 7. `[4]` last: 15 to 27 lines at 684 B. |
| 261208-083051-8094ac (`cc344edc32`) | 16 colour spellings (operand orders, groupings, `+`, `u` suffix, `(u32)` casts on the L5 form) | best stays 3 lines (tag-first, with or without `u`); others 6 to 24 |
| 261208-083912-f800c9 (`cc344edc32`) | 61 orders of the eight later packet stores (positions of `[3]` and `[5]`, ascending, descending, grouped) | **MATCH**: `2 4 3 5 7 9 6 8`, `2 4 3 7 5 9 6 8`, `2 4 3 7 9 5 6 8`. Next: 2 lines (score 20 and 60); the batch-2 order `2 4 7 9 3 5 6 8` 3 lines |
| 261208-085547-614662 (`cc344edc32`), linked | 4: the committed text (`F-plain`: `for (band = 0; ...)`, defined-behaviour spellings of `packet[2]`, `packet[4]` and the products); `u8 band = 0;` in the declaration; plain `position.y << 16`; plain `s32` products | all four linked MATCH |
| 261208-090043-5de62e (`556a9c34fe`), linked | 5: `(u32)` casts on the colour shifts (extentlint), with `u` suffix, blue first, `(u32)red`, control | all five linked MATCH |

127 forms in six jobs. No permuter run: the brief asks for one on the best non-matching form, and the form matched.

## Lessons

- A halfword local that takes `byte - halfword` makes cc1 do the subtraction in a halfword: the byte load stays `lbu` + shifts
  (the extension is into a halfword register, which combine does not fold into `lb`) and the other operand is read `lhu`
  without a cast. When a target shows `lbu`/`sll 24`/`sra 24` beside an `lhu` of a signed field, try the narrow destination
  before any register-held byte.
- A value in a caller-saved register plus a copy in a callee-saved one, extended again at a late use, is one halfword local
  whose early uses CSE took from the expression's own register; no copy local is needed.
- `tools/commitorder.py` counts only a job whose command is `make check` itself (or `bash -ec 'make check; ...'` with nothing
  after it that the gate cannot read): a bundle with `| tail` or `|| true` steps is not counted, so submit the plain check first.
